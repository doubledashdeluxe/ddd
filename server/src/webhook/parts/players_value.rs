use std::fmt::{Display, Formatter, Result};

use heapless::Vec;

use crate::formats::online::*;
use crate::player::Name;
use crate::webhook::util;

pub struct PlayersValue {
    pub karts: Vec<Kart, MAX_ROOM_KART_COUNT>,
    pub has_ranks: bool,
}

impl Display for PlayersValue {
    fn fmt(&self, f: &mut Formatter) -> Result {
        let max_name_count = self.karts.iter().map(|kart| kart.names.len()).max().unwrap_or(0);

        let point_diff_width =
            util::point_diff_width(self.karts.iter().map(|kart| kart.point_diff));

        let points_width = util::points_width(self.karts.iter().map(|kart| kart.points));

        for (rank, kart) in self.karts.iter().enumerate() {
            if rank != 0 {
                writeln!(f)?;
            }
            if self.has_ranks {
                write!(f, "`{} ", util::rank_emoji(rank))?;
            } else {
                write!(f, "`")?;
            }

            write!(f, "{} ", util::team_emoji(kart.team))?;

            for i in 0..max_name_count {
                let name: Option<[u8; _]> = kart.names.get(i).map(|name| (*name).into());
                let name = name.as_ref().and_then(|name| str::from_utf8(name).ok());
                let name = name.unwrap_or("   ");
                write!(f, "{name} ")?;
            }

            if let Some(time) = kart.time {
                let milliseconds = time % 1000;
                let seconds = time / 1000;
                let minutes = seconds / 60;
                let seconds = seconds % 60;
                write!(f, "{minutes:02}:{seconds:02}:{milliseconds:03} ")?;
            }

            if let Some(point_diff) = kart.point_diff {
                write!(f, "{:+point_diff_width$} {:points_width$}`", point_diff, kart.points)?;
            } else {
                write!(f, "{:points_width$}`", kart.points)?;
            }
        }

        Ok(())
    }
}

pub struct Kart {
    pub team: u8,
    pub names: Vec<Name, MAX_KART_PLAYER_COUNT>,
    pub time: Option<u32>,
    pub point_diff: Option<i32>,
    pub points: u16,
}
