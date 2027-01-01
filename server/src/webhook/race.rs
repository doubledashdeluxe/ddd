use std::fmt::{Display, Formatter, Result};

use heapless::Vec;
use serde::Serialize;

use crate::base64;
use crate::courses::{Course, Courses};
use crate::formats::online::*;
use crate::ser;
use crate::storage;
use crate::storage::race::Team;
use crate::webhook::parts::{AvatarUrl, Footer, Kart, PlayersValue, RoomName, RoomUrl};
use crate::webhook::util;

#[derive(Serialize)]
pub struct Race<'a> {
    username: &'a str,
    #[serde(serialize_with = "ser::serialize_display")]
    avatar_url: AvatarUrl<'a>,
    embeds: (Embed<'a>,),
}

impl<'a> Race<'a> {
    pub fn new(
        courses: &'a Courses,
        username: &'a str,
        url: &'a str,
        race: &mut storage::Race,
    ) -> Self {
        let avatar_url = AvatarUrl { base_url: url };
        let room_number = race.room_number;
        let author = Author {
            name: RoomName { room_number: Some(room_number), has_host: race.host_pk.is_some() },
            url: RoomUrl { base_url: url, room_number },
        };
        let course_value = courses
            .get(&race.course_hash)
            .map_or(CourseValue::Hash(race.course_hash), CourseValue::Course);
        let course_field =
            CourseField { name: CourseName { is_race: race.mode.is_race() }, value: course_value };
        race.karts.sort_unstable_by_key(|kart| kart.result_index);
        let karts: Vec<_, _> = race
            .karts
            .iter()
            .map(|kart| Kart {
                team: kart.team,
                names: kart.players.iter().map(|player| player.name).collect(),
                time: Some(kart.result_time),
                point_diff: Some(i32::from(kart.result_points) - i32::from(kart.points)),
                points: kart.result_points,
            })
            .collect();
        let players_field =
            PlayersField { name: "Players", value: PlayersValue { karts, has_ranks: true } };
        let fields = if race.format == RoomOptionFormat::FreeForAll {
            Fields::FreeForAll(course_field, players_field)
        } else {
            let teams = race.teams();
            let teams_field = TeamsField {
                name: "Teams",
                value: TeamsValue { has_host: race.host_pk.is_some(), teams },
            };
            Fields::Teams(course_field, players_field, teams_field)
        };
        let footer_text = FooterText {
            frame_rate: race.frame_rate,
            engine_size: race.engine_size,
            item_mode: race.item_mode,
            lap_count: race.lap_count,
            has_host: race.host_pk.is_some(),
            race_count: race.race_count,
            race_index: race.race_index,
            spectator_count: race.spectator_count,
        };
        let embed = Embed {
            author,
            title: Title { race_number: race.number, mode: race.mode },
            url: Url { base_url: url, race_number: race.number },
            fields,
            footer: Footer { text: footer_text },
        };
        Self { username, avatar_url, embeds: (embed,) }
    }
}

#[derive(Serialize)]
struct Embed<'a> {
    author: Author<'a>,
    #[serde(serialize_with = "ser::serialize_display")]
    title: Title,
    #[serde(serialize_with = "ser::serialize_display")]
    url: Url<'a>,
    fields: Fields<'a>,
    footer: Footer<FooterText>,
}

#[derive(Serialize)]
struct Author<'a> {
    #[serde(serialize_with = "ser::serialize_display")]
    name: RoomName,
    #[serde(serialize_with = "ser::serialize_display")]
    url: RoomUrl<'a>,
}

struct Title {
    race_number: u64,
    mode: ModeIndex,
}

impl Display for Title {
    fn fmt(&self, f: &mut Formatter) -> Result {
        write!(f, "{} #{}", self.mode, self.race_number)
    }
}

struct Url<'a> {
    base_url: &'a str,
    race_number: u64,
}

impl Display for Url<'_> {
    fn fmt(&self, f: &mut Formatter) -> Result {
        write!(f, "{}/matches/{}", self.base_url, self.race_number)
    }
}

#[derive(Serialize)]
#[serde(untagged)]
enum Fields<'a> {
    FreeForAll(CourseField<'a>, PlayersField),
    Teams(CourseField<'a>, PlayersField, TeamsField),
}

#[derive(Serialize)]
struct CourseField<'a> {
    #[serde(serialize_with = "ser::serialize_display")]
    name: CourseName,
    value: CourseValue<'a>,
}

struct CourseName {
    is_race: bool,
}

impl Display for CourseName {
    fn fmt(&self, f: &mut Formatter) -> Result {
        let name = if self.is_race { "Course" } else { "Stage" };
        write!(f, "{name}")
    }
}

#[derive(Serialize)]
#[serde(untagged)]
enum CourseValue<'a> {
    #[serde(serialize_with = "ser::serialize_display")]
    Course(&'a Course),
    #[serde(with = "base64")]
    Hash([u8; 32]),
}

#[derive(Serialize)]
struct PlayersField {
    name: &'static str,
    #[serde(serialize_with = "ser::serialize_display")]
    value: PlayersValue,
}

#[derive(Serialize)]
struct TeamsField {
    name: &'static str,
    #[serde(serialize_with = "ser::serialize_display")]
    value: TeamsValue,
}

struct TeamsValue {
    has_host: bool,
    teams: Vec<Team, MAX_TEAM_COUNT>,
}

impl Display for TeamsValue {
    fn fmt(&self, f: &mut Formatter) -> Result {
        let point_diff_width =
            util::point_diff_width(self.teams.iter().map(|team| Some(team.point_diff)));

        let points_width = util::points_width(self.teams.iter().map(|team| team.points));

        for (rank, team) in self.teams.iter().enumerate() {
            if rank != 0 {
                writeln!(f)?;
            }
            write!(f, "`{} ", util::rank_emoji(rank))?;

            write!(f, "{} ", util::team_emoji(team.team))?;

            if self.has_host {
                write!(f, "{:+point_diff_width$} {:points_width$}`", team.point_diff, team.points)?;
            } else {
                write!(f, "{:point_diff_width$}`", team.point_diff)?;
            }
        }

        Ok(())
    }
}

struct FooterText {
    frame_rate: FrameRate,
    engine_size: Option<RoomOptionEngineSize>,
    item_mode: Option<RoomOptionItemMode>,
    lap_count: Option<u8>,
    has_host: bool,
    race_count: u8,
    race_index: u8,
    spectator_count: u64,
}

impl Display for FooterText {
    fn fmt(&self, f: &mut Formatter) -> Result {
        write!(f, "{}", self.frame_rate)?;

        if let Some(engine_size) = self.engine_size {
            write!(f, " · {engine_size}")?;
        }

        if let Some(item_mode) = self.item_mode {
            write!(f, " · {item_mode}")?;
        }

        if let Some(lap_count) = self.lap_count
            && lap_count != 0
        {
            let name = if lap_count == 1 { "Lap" } else { "Laps" };
            write!(f, " · {lap_count} {name}")?;
        }

        if self.has_host {
            write!(f, " · {}/{}", self.race_index + 1, self.race_count)?;
        } else {
            write!(f, " · #{}", self.race_index + 1)?;
        }

        if self.spectator_count != 0 {
            write!(f, " · \u{1f440} {}", self.spectator_count)?;
        }

        Ok(())
    }
}
