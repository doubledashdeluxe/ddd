use serde::{Deserialize, Deserializer, Serialize};

use crate::mmr::Mmr;
use crate::player::Name;

#[derive(Clone, Copy, Debug, Serialize, Deserialize)]
pub struct Player {
    #[serde(skip)]
    pub profile: u8,
    pub number: u64,
    pub name: Name,
    #[serde(deserialize_with = "deserialize_mmr")]
    pub mmr: Mmr,
}

#[expect(clippy::unnecessary_wraps)]
fn deserialize_mmr<'de, D: Deserializer<'de>>(deserializer: D) -> Result<Mmr, D::Error> {
    Ok(Mmr::deserialize(deserializer).unwrap_or_default())
}
