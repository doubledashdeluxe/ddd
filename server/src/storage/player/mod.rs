pub use crate::storage::player::id::Id;

use std::time::Duration;

use heapless::LinearMap;
use jiff::fmt::serde::unsigned_duration::required;
use serde::{Deserialize, Serialize};

use crate::base64;
use crate::crypto::PublicKey;
use crate::formats::online::{MODE_INDEX_COUNT, ModeIndex};
use crate::mmr::Mmr;
use crate::player::Name;

mod id;

#[derive(Clone, Debug, Serialize, Deserialize)]
pub struct Player {
    #[serde(skip)]
    pub number: u64,
    #[serde(with = "base64")]
    pub client_pk: PublicKey,
    pub profile: u8,
    pub name: Name,
    pub mmrs: LinearMap<ModeIndex, Mmr, MODE_INDEX_COUNT>,
    #[serde(rename = "match_count")]
    pub race_count: u64,
    #[serde(with = "required")]
    pub play_time: Duration,
}

impl Player {
    pub const fn id(&self) -> Id {
        Id { client_pk: self.client_pk, profile: self.profile }
    }
}
