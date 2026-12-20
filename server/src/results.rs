use std::cmp::Reverse;
use std::iter;

use heapless::Vec;
use skillratings::MultiTeamOutcome;
use skillratings::weng_lin::{self, WengLinConfig};

use crate::formats::online::*;
use crate::kart::Kart;
use crate::mmr::Mmr;

pub fn compute(
    has_host: bool,
    karts: &mut [Kart],
    team_count: u8,
    mode_index: ModeIndex,
    team_state: Option<&ServerTeamStateMain>,
    race_karts: &Vec<Option<ServerRaceKart>, MAX_ROOM_KART_COUNT>,
) -> Vec<ServerResult, MAX_ROOM_KART_COUNT> {
    let mut results: Vec<_, _> = karts
        .iter()
        .enumerate()
        .map(|(i, kart)| {
            let result_time = match (mode_index, &race_karts[i]) {
                (ModeIndex::Balloon, Some(race_kart)) => race_kart.time,
                (ModeIndex::Balloon, _) => 0,
                (_, Some(race_kart)) if race_kart.lap == 0 => race_kart.time,
                (_, _) => MAX_TIME,
            };
            ServerResult { kart_index: i as u8, result_time, points: kart.points }
        })
        .collect();

    if mode_index == ModeIndex::Balloon {
        results.sort_unstable_by_key(|result| Reverse(result.result_time));
    } else {
        results.sort_unstable_by_key(|result| result.result_time);
    }

    if has_host {
        for (i, result) in results.iter_mut().enumerate() {
            result.points += POINTS[karts.len() - 2][i];
        }
    } else {
        let mut teams_and_ranks: Vec<(Vec<_, MAX_ROOM_PLAYER_COUNT>, _), MAX_ROOM_KART_COUNT> =
            iter::repeat_n((Vec::new(), MultiTeamOutcome::new(usize::MAX)), team_count as usize)
                .collect();
        let mut indices: Vec<Vec<_, MAX_ROOM_PLAYER_COUNT>, MAX_ROOM_KART_COUNT> =
            iter::repeat_n(Vec::new(), team_count as usize).collect();

        for (i, result) in results.iter().enumerate() {
            let kart_index = result.kart_index;
            let team =
                team_state.map_or(kart_index, |team_state| team_state.teams[kart_index as usize]);
            let (ratings, rank) = &mut teams_and_ranks[team as usize];
            for (j, player) in karts[kart_index as usize].players().iter().enumerate() {
                ratings.push(player.mmrs.get(&mode_index).copied().unwrap_or_default().0).unwrap();
                indices[team as usize].push((i, j)).unwrap();
            }
            *rank = MultiTeamOutcome::new(rank.rank() - POINTS[karts.len() - 2][i] as usize);
        }

        let teams_and_ranks: Vec<_, MAX_ROOM_KART_COUNT> =
            teams_and_ranks.iter().map(|(team, rank)| (team.as_slice(), *rank)).collect();
        let ratings =
            weng_lin::weng_lin_multi_team(teams_and_ranks.as_slice(), &WengLinConfig::new());

        for (rating, (result_index, player_index)) in
            ratings.iter().flatten().zip(indices.iter().flatten())
        {
            let kart_index = results[*result_index].kart_index;
            let kart = &mut karts[kart_index as usize];
            kart.players_mut()[*player_index].mmrs.insert(mode_index, Mmr(*rating)).unwrap();
        }

        for result in &mut results {
            let kart = &karts[result.kart_index as usize];
            result.points = kart.mmr(mode_index);
        }
    }

    results
}

pub const POINTS: [&[u16]; 7] = [
    &[10, 0],
    &[10, 4, 0],
    &[10, 6, 3, 0],
    &[10, 7, 4, 2, 0],
    &[10, 7, 5, 3, 1, 0],
    &[10, 8, 6, 4, 2, 1, 0],
    &[10, 8, 6, 4, 3, 2, 1, 0],
];
