pub use crate::config::credential::Credential;

use std::fs;
use std::io::ErrorKind;
use std::path::Path;
use std::str::FromStr;
use std::sync::Arc;

use anyhow::{Error, Result};
use arc_swap::ArcSwap;
use cini::{Callback, CallbackKind, Ini};
use log::{info, warn};

use crate::config::denied_clients::DeniedClients;
use crate::config::denied_names::DeniedNames;
use crate::formats::online;

mod credential;
mod denied_clients;
mod denied_names;

#[derive(Debug)]
pub struct Config {
    pub name: String,
    pub url: String,
    pub motd: heapless::String<{ online::MAX_MOTD_LENGTH }>,
    pub shards: usize,
    pub buffers_per_shard: usize,
    pub max_connections_per_shard: usize,
    pub max_clients: usize,
    pub max_rooms_per_frame_rate: usize,
    pub max_spectators_per_room: usize,
    pub s3_host: Option<String>,
    pub s3_region: Option<String>,
    pub s3_access_key: Option<Credential>,
    pub s3_secret_key: Option<Credential>,
    pub discord_rooms_webhook: Option<Credential>,
    pub discord_race_webhook: Option<Credential>,
    pub denied_clients: DeniedClients,
    pub denied_names: DeniedNames,
}

impl Config {
    pub fn read(config_path: Option<&Path>, credentials_path: &Path) -> Result<Self> {
        let config_path = config_path.unwrap_or_else(|| "run".as_ref());
        let config_path = config_path.join("ddd-server.conf");
        info!("Config path: {}", config_path.display());
        let mut config = match fs::read_to_string(&config_path) {
            Err(e) if e.kind() == ErrorKind::NotFound => {
                info!("{} not found, using default configuration", config_path.display());
                Self::default()
            }
            r => r?.parse()?,
        };
        config.s3_access_key = Credential::load(credentials_path, "s3-access-key")?;
        config.s3_secret_key = Credential::load(credentials_path, "s3-secret-key")?;
        config.discord_rooms_webhook = Credential::load(credentials_path, "discord-rooms-webhook")?;
        config.discord_race_webhook = Credential::load(credentials_path, "discord-match-webhook")?;
        let config_path = config_path.parent().unwrap();
        config.denied_clients = DeniedClients::read(config_path)?;
        config.denied_names = DeniedNames::read(config_path)?;
        for line in format!("{config:#?}").lines() {
            info!("{line}");
        }
        Ok(config)
    }

    pub fn s3(&self) -> Option<S3Config<'_>> {
        if let (Some(host), Some(region), Some(access_key), Some(secret_key)) =
            (&self.s3_host, &self.s3_region, &self.s3_access_key, &self.s3_secret_key)
        {
            Some(S3Config { host, region, access_key, secret_key })
        } else {
            None
        }
    }
}

impl Default for Config {
    fn default() -> Self {
        Self {
            name: "DDD Dev Server".to_owned(),
            url: "https://dev.ddd.gg".to_owned(),
            motd: "It works!!".try_into().unwrap(),
            shards: 0,
            buffers_per_shard: 5000,
            max_connections_per_shard: 5000,
            max_clients: 20000,
            max_rooms_per_frame_rate: 20000,
            max_spectators_per_room: 1000,
            s3_host: None,
            s3_region: None,
            s3_access_key: None,
            s3_secret_key: None,
            discord_rooms_webhook: None,
            discord_race_webhook: None,
            denied_clients: DeniedClients::default(),
            denied_names: DeniedNames::default(),
        }
    }
}

impl FromStr for Config {
    type Err = !;

    fn from_str(s: &str) -> Result<Self, Self::Err> {
        let mut config = Self::default();
        config.parse_str(s)?;
        Ok(config)
    }
}

impl Ini for Config {
    type Err = !;

    fn callback(&mut self, cb: Callback) -> Result<(), Self::Err> {
        let CallbackKind::Directive(Some("Config"), key, value) = cb.kind else {
            if let CallbackKind::Section(section) = cb.kind
                && section != "Config"
            {
                warn!("Unexpected section \"{section}\"");
            }
            return Ok(());
        };

        let parse_string = |field| parse(field, key, value, |value| Ok(value.parse()?));
        let parse_motd = |field| parse(field, key, value, |value| Ok(value.parse()?));
        let parse_number = |field, limit| {
            parse(field, key, value, |value| {
                let value = value.parse()?;
                anyhow::ensure!(value <= limit);
                Ok(value)
            });
        };
        let parse_optional_string =
            |field| parse(field, key, value, |value| Ok(Some(value.to_owned())));

        match key {
            "name" => parse_string(&mut self.name),
            "url" => parse_string(&mut self.url),
            "motd" => parse_motd(&mut self.motd),
            "shards" => parse_number(&mut self.shards, 4096),
            "buffers_per_shard" => parse_number(&mut self.buffers_per_shard, 65536),
            "max_connections_per_shard" => parse_number(&mut self.max_connections_per_shard, 65536),
            "max_clients" => parse_number(&mut self.max_clients, 65536),
            "max_rooms_per_frame_rate" => parse_number(&mut self.max_rooms_per_frame_rate, 32768),
            "max_spectators_per_room" => parse_number(&mut self.max_spectators_per_room, 65536),
            "s3_host" => parse_optional_string(&mut self.s3_host),
            "s3_region" => parse_optional_string(&mut self.s3_region),
            _ => warn!("Unexpected key \"{key}\""),
        }
        Ok(())
    }
}

fn parse<V, P>(field: &mut V, key: &str, value: Option<&str>, parse: P)
where
    P: Fn(&str) -> Result<V, Error>,
{
    let Some(value) = value else {
        warn!("Unexpected empty value for key \"{key}\"");
        return;
    };

    match parse(value) {
        Ok(value) => *field = value,
        Err(e) => warn!("Unexpected value \"{value}\" for key \"{key}\": {e}"),
    }
}

pub type SharedConfig = Arc<ArcSwap<Config>>;

pub struct S3Config<'a> {
    pub host: &'a str,
    pub region: &'a str,
    pub access_key: &'a Credential,
    pub secret_key: &'a Credential,
}
