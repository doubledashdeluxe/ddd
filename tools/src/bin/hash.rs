use std::fs;
use std::io;
use std::str::FromStr;

use anyhow::{Context, Result};
use bpaf::{OptionParser, Parser};
use cini::{Callback, CallbackKind, Ini};
use ct_codecs::{Base64UrlSafe, Encoder};
use orion::hazardous::hash::blake2::blake2b::Hasher::Blake2b256;
use rawzip::{CompressionMethod, ZipArchive, ZipFileHeaderRecord, ZipSliceArchive};
use yazi::Format;

fn main() -> Result<()> {
    let options = options().run();
    for input in options.inputs {
        hash(&input).with_context(|| format!("failed to hash {input}"))?;
    }
    Ok(())
}

fn options() -> OptionParser<Options> {
    let inputs = bpaf::positional("input").some("want at least one input");
    bpaf::construct!(Options { inputs }).to_options()
}

#[derive(Debug)]
struct Options {
    inputs: Vec<String>,
}

#[expect(clippy::print_stdout)]
fn hash(input: &str) -> Result<()> {
    let input = fs::read(input)?;
    let archive = ZipArchive::from_slice(input)?;

    let name = "trackinfo.ini";
    let r = archive.entries().find_map(|entry| {
        let entry = match entry {
            Ok(entry) => entry,
            Err(e) => return Some(Err(e)),
        };
        let path = entry.file_path().as_bytes();
        path.strip_suffix(name.as_bytes()).map(|prefix| Ok((entry, prefix)))
    });
    let Some(r) = r else { anyhow::bail!("{name} not found") };
    let (entry, prefix) = r?;

    let info = read(&archive, &entry)?;
    let info = str::from_utf8(&info)?;
    let info: Info = info.parse()?;

    let name = "hash.bin";
    let entry = archive.entries().find_map(|entry| {
        let entry = match entry {
            Ok(entry) => entry,
            Err(e) => return Some(Err(e)),
        };
        let path = entry.file_path().as_bytes();
        path.strip_prefix(prefix).filter(|n| n == &name.as_bytes()).map(|_| Ok(entry))
    });
    let hash = if let Some(entry) = entry {
        let entry = entry?;

        let hash = read(&archive, &entry)?;
        anyhow::ensure!(hash.len() == 32);
        hash
    } else {
        let name = "track.arc";
        let entry = archive.entries().find_map(|entry| {
            let entry = match entry {
                Ok(entry) => entry,
                Err(e) => return Some(Err(e)),
            };
            let path = entry.file_path().as_bytes();
            path.strip_prefix(prefix).filter(|n| n == &name.as_bytes()).map(|_| Ok(entry))
        });
        let Some(entry) = entry else { anyhow::bail!("{name} not found") };
        let entry = entry?;

        let track = read(&archive, &entry)?;
        anyhow::ensure!(!matches!(track.get(..4), Some(b"Yaz0" | b"Yaz1")));
        Blake2b256.digest(&track).unwrap().as_ref().to_vec()
    };

    let mut s = [0; 64];
    let hash = Base64UrlSafe::encode_to_str(&mut s, hash).unwrap();

    println!("        ({:?}, {:?}, {hash:?}),", info.name, info.author);

    Ok(())
}

fn read(archive: &ZipSliceArchive<Vec<u8>>, entry: &ZipFileHeaderRecord) -> Result<Vec<u8>> {
    let compression_method = entry.compression_method();
    let wayfinder = entry.wayfinder();
    let entry = archive.get_entry(wayfinder)?;

    if compression_method == CompressionMethod::STORE {
        return Ok(entry.data().to_vec());
    }

    anyhow::ensure!(compression_method == CompressionMethod::DEFLATE);
    let (data, _) =
        yazi::decompress(entry.data(), Format::Raw).map_err(|e| anyhow::anyhow!("{e:?}"))?;
    let mut reader = entry.verifying_reader(&*data);
    io::copy(&mut reader, &mut io::empty())?;
    Ok(data)
}

#[derive(Debug, Default)]
struct Info {
    name: String,
    author: String,
}

impl FromStr for Info {
    type Err = !;

    fn from_str(s: &str) -> Result<Self, Self::Err> {
        let mut info = Self::default();
        info.parse_str(s)?;
        Ok(info)
    }
}

impl Ini for Info {
    type Err = !;

    fn callback(&mut self, cb: Callback) -> Result<(), Self::Err> {
        match cb.kind {
            CallbackKind::Directive(Some("Config"), "trackname", Some(value)) => {
                value.clone_into(&mut self.name);
            }
            CallbackKind::Directive(Some("Config"), "author", Some(value)) => {
                value.clone_into(&mut self.author);
            }
            _ => (),
        }
        Ok(())
    }
}
