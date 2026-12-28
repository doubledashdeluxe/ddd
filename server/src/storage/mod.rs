pub use crate::storage::batch::Batch;
pub use crate::storage::player::Id as PlayerId;
pub use crate::storage::player::Player;
pub use crate::storage::race::Race;
pub use crate::storage::stats::Stats;
pub use crate::storage::worker::Worker;

use std::fs::{self, DirEntry};
use std::path::Path;
use std::sync::mpsc::{SyncSender, TrySendError};

use anyhow::{Context, Result, anyhow};
use jiff::Timestamp;
use jiff::tz::TimeZone;
use scc::HashMap;

use crate::dir_entry;
use crate::storage::init::Init;
use crate::website::Init as WebsiteInit;

pub mod race;

mod batch;
mod init;
mod player;
mod replay;
mod stats;
mod worker;

#[derive(Debug)]
pub struct Storage {
    batch_sender: SyncSender<Batch>,
    players: HashMap<PlayerId, Player>,
}

impl Storage {
    pub fn load(
        batch_sender: SyncSender<Batch>,
        path: impl AsRef<Path>,
    ) -> Result<(Self, Init, WebsiteInit)> {
        let path = path.as_ref();

        let tmp_path = path.join("tmp");
        fs::create_dir_all(&tmp_path)?;

        let mut init = Init::new(path.to_owned(), tmp_path);
        let mut website_init = WebsiteInit::default();
        let now = Timestamp::now().to_zoned_datetime(TimeZone::UTC).into();

        let players_path = path.join("players");
        fs::create_dir_all(&players_path)?;
        let players = HashMap::new();
        for entry in fs::read_dir(&players_path)? {
            let entry = entry?;

            let number = update_number(&entry, &mut init.player_number, "player")?;

            let mut player: Player = dir_entry::read_json(&entry, "player")?;
            player.number = number;
            let id = player.id();
            let name = player.name;

            init.player_numbers.insert(id, number);

            website_init.player_numbers.insert(id, number);
            website_init.player_names.insert(number, name);
            website_init.rankings.add_player(&player);

            players.insert_sync(id, player).map_err(|_| anyhow!("duplicate player {id:?}"))?;
        }

        let races_path = path.join("matches");
        fs::create_dir_all(&races_path)?;
        for entry in fs::read_dir(&races_path)? {
            let entry = entry?;

            let number = update_number(&entry, &mut init.race_number, "race")?;

            let mut race: Race = dir_entry::read_json(&entry, "race")?;
            race.number = number;
            let room_number = race.room_number;
            let next_room_number = room_number.checked_add(1).context("too many rooms")?;
            init.room_number = init.room_number.max(next_room_number);

            website_init.rankings.add_race(now, &race);
            website_init.stats.add(&race);
        }

        let replays_path = path.join("replays");
        fs::create_dir_all(&replays_path)?;

        let stats_path = path.join("stats");
        fs::create_dir_all(&stats_path)?;
        for entry in fs::read_dir(&stats_path)? {
            let entry = entry?;

            let dt = dir_entry::extract_json_stem(&entry, "stats")?;

            let mut stats: Stats = dir_entry::read_json(&entry, "stats")?;
            stats.dt = dt;

            website_init.stats.max(&stats);
        }

        Ok((Self { batch_sender, players }, init, website_init))
    }

    pub fn read_player<R>(&self, player_id: &PlayerId, f: impl Fn(Option<&Player>) -> R) -> R {
        self.players.read_sync(player_id, |_, player| f(Some(player))).unwrap_or_else(|| f(None))
    }

    pub fn store(&self, batch: Batch) -> Option<Batch> {
        for player in &batch.players {
            self.players.upsert_sync(player.id(), player.clone());
        }

        match self.batch_sender.try_send(batch) {
            Err(TrySendError::Full(batch)) => Some(batch),
            r => {
                r.unwrap();
                None
            }
        }
    }
}

fn update_number(entry: &DirEntry, init_number: &mut u64, name: &str) -> Result<u64> {
    let number: u64 = dir_entry::extract_json_stem(entry, name)?;
    let next_number = number.checked_add(1).with_context(|| format!("too many {name}s"))?;
    *init_number = (*init_number).max(next_number);
    Ok(number)
}
