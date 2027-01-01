use std::collections::HashMap;
use std::fmt::{self, Display, Formatter};
use std::time::Instant;

use heapless::Vec;
use serde::{Serialize, Serializer};

use crate::base64;
use crate::formats::online::*;
use crate::formats::version;
use crate::rooms;
use crate::ser;
use crate::storage::Stats;
use crate::webhook::parts::{AvatarUrl, Footer, Kart, PlayersValue, RoomName, RoomUrl};
use crate::website::Duration;

#[derive(Serialize)]
pub struct Rooms<'a> {
    username: &'a str,
    #[serde(serialize_with = "ser::serialize_display")]
    avatar_url: AvatarUrl<'a>,
    embeds: Vec<Embed<'a>, 10>,
}

impl<'a> Rooms<'a> {
    pub fn new(
        username: &'a str,
        url: &'a str,
        stats: &Stats,
        room_numbers: &HashMap<u128, u64>,
        rooms: &rooms::Rooms,
    ) -> Self {
        let avatar_url = AvatarUrl { base_url: url };
        let player_count_field = Field::new("Players", stats.player_count, true);
        let room_count_field = Field::new("Rooms", stats.room_count, true);
        let version_field = Field::new("Version", version::VERSION, true);
        let stats_embed =
            StatsEmbed { fields: (player_count_field, room_count_field, version_field) };
        let mut embeds = Vec::from_array([Embed::Stats(stats_embed)]);
        for frame_rate in FrameRate::VARIANTS {
            rooms.iter(frame_rate, |room| {
                let room_number = room_numbers.get(&room.id()).copied();
                let pack_field = Field::new("Pack", PackValue { hash: *room.pack().hash() }, false);
                let karts = room
                    .karts()
                    .iter()
                    .enumerate()
                    .map(|(i, kart)| Kart {
                        team: if room.has_teams() { kart.team } else { i as u8 },
                        names: kart.players().iter().map(|player| player.name).collect(),
                        time: None,
                        point_diff: None,
                        points: kart.points,
                    })
                    .collect();
                let players_field =
                    Field::new("Players", PlayersValue { karts, has_ranks: false }, false);
                let footer_text = RoomFooterText {
                    mode: room.mode_index(),
                    frame_rate,
                    spectator_count: room.spectator_count(),
                    start: room.start(),
                };
                let room_embed = RoomEmbed {
                    title: RoomName { room_number, has_host: room.has_host() },
                    url: room_number.map(|room_number| RoomUrl { base_url: url, room_number }),
                    fields: (pack_field, players_field),
                    footer: Footer { text: footer_text },
                };
                embeds.push(Embed::Room(room_embed)).is_ok()
            });
        }
        Self { username, avatar_url, embeds }
    }
}

#[derive(Serialize)]
#[serde(untagged)]
enum Embed<'a> {
    Stats(StatsEmbed),
    Room(RoomEmbed<'a>),
}

#[derive(Serialize)]
struct StatsEmbed {
    fields: (Field<u64>, Field<u64>, Field<&'static str>),
}

#[derive(Serialize)]
struct RoomEmbed<'a> {
    #[serde(serialize_with = "ser::serialize_display")]
    title: RoomName,
    #[serde(skip_serializing_if = "Option::is_none")]
    #[serde(serialize_with = "serialize_room_url")]
    url: Option<RoomUrl<'a>>,
    fields: (Field<PackValue>, Field<PlayersValue>),
    footer: Footer<RoomFooterText>,
}

#[expect(clippy::ref_option)]
fn serialize_room_url<S: Serializer>(
    room_url: &Option<RoomUrl<'_>>,
    serializer: S,
) -> Result<S::Ok, S::Error> {
    ser::serialize_display(room_url.as_ref().unwrap(), serializer)
}

struct PackValue {
    hash: [u8; 32],
}

impl Display for PackValue {
    fn fmt(&self, f: &mut Formatter) -> fmt::Result {
        base64::display(&self.hash).fmt(f)
    }
}

struct RoomFooterText {
    mode: ModeIndex,
    frame_rate: FrameRate,
    spectator_count: usize,
    start: Instant,
}

impl Display for RoomFooterText {
    fn fmt(&self, f: &mut Formatter) -> fmt::Result {
        write!(f, "{} · {}", self.mode, self.frame_rate)?;

        if self.spectator_count != 0 {
            write!(f, " · \u{1f440} {}", self.spectator_count)?;
        }

        let uptime = Duration(self.start.elapsed());
        write!(f, " · {uptime}")
    }
}

#[derive(Serialize)]
struct Field<T: Display> {
    name: &'static str,
    #[serde(serialize_with = "ser::serialize_display")]
    value: T,
    inline: bool,
}

impl<T: Display> Field<T> {
    const fn new(name: &'static str, value: T, inline: bool) -> Self {
        Self { name, value, inline }
    }
}
