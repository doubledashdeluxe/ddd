use std::fmt::{self, Debug, Formatter};
use std::fs;
use std::io::ErrorKind;
use std::path::Path;
use std::str::FromStr;

use anyhow::{Error, Result};
use log::info;

use crate::base64;
use crate::crypto::PublicKey;

#[derive(Default)]
pub struct DeniedClients(Vec<PublicKey>);

impl DeniedClients {
    pub fn read(path: &Path) -> Result<Self> {
        let path = path.join("denied-clients");
        match fs::read_to_string(&path) {
            Err(e) if e.kind() == ErrorKind::NotFound => {
                info!("{} not found, all clients are allowed", path.display());
                Ok(Self::default())
            }
            r => Ok(r?.parse()?),
        }
    }

    pub fn contains(&self, pk: &PublicKey) -> bool {
        self.0.binary_search(pk).is_ok()
    }
}

impl Debug for DeniedClients {
    fn fmt(&self, f: &mut Formatter) -> fmt::Result {
        write!(f, "DeniedClients({})", self.0.len())
    }
}

impl FromStr for DeniedClients {
    type Err = Error;

    fn from_str(pks: &str) -> Result<Self, Self::Err> {
        let pks: Result<Vec<_>> = pks.lines().map(|pk| Ok(base64::decode(pk)?)).collect();
        let mut pks = pks?;
        pks.sort_unstable();
        Ok(Self(pks))
    }
}
