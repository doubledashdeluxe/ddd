use std::fmt::{self, Result, Write};

use crate::courses::Courses;
use crate::formats::online::RoomOptionFormat;
use crate::storage::race::{Kart, Race, Team};
use crate::website::backend::Backend;
use crate::website::course_name;
use crate::website::html::Children;
use crate::website::link;
use crate::website::pack_link;
use crate::website::path_printer::PathPrinter;
use crate::website::rank::Rank;
use crate::website::spectator_count;
use crate::website::timestamp;

pub fn write(courses: &Courses, race: &mut Race, backend: &mut impl Backend) {
    let (mode, number) = (race.mode, race.number);

    let write = |body: &mut Children<_>, path_printer: &PathPrinter| {
        write_ul(courses, race, body, path_printer)?;
        write_player_table(race, body, path_printer)?;
        if race.format != RoomOptionFormat::FreeForAll {
            write_team_table(race, body)?;
        }
        Ok(())
    };

    backend.write_page(
        format_args!("{mode} #{number}"),
        write,
        "matches",
        number,
        365 * 24 * 60 * 60,
    );
}

fn write_ul(
    courses: &Courses,
    race: &Race,
    body: &mut Children<impl Write>,
    path_printer: &PathPrinter,
) -> Result {
    let mut ul = body.element("ul")?.children()?;

    let mut li = ul.element("li")?.children()?;
    let mut a = li.element("a")?;
    let href = format_args!("rooms/{}", race.room_number);
    a.attribute("href")?.value(path_printer.print_page(href))?;
    let name = if race.host_pk.is_some() { "Personal" } else { "Worldwide" };
    a.content(format_args!("{name} Room #{}", race.room_number))?;
    li.finish()?;

    let mut li = ul.element("li")?.children()?;
    li.content("Course:")?;
    let mut a = li.element("a")?;
    let href = format_args!("rankings/courses");
    a.attribute("href")?.value(path_printer.print_page(href))?;
    a.content(course_name::fmt(courses, &race.course_hash))?;
    li.finish()?;

    pack_link::write(&race.pack_hash, &mut ul, path_printer)?;

    ul.element("li")?.content(race.frame_rate)?;

    if let Some(engine_size) = race.engine_size {
        ul.element("li")?.content(engine_size)?;
    }

    if let Some(item_mode) = race.item_mode {
        ul.element("li")?.content(item_mode)?;
    }

    if let Some(lap_count) = race.lap_count
        && lap_count != 0
    {
        let name = if lap_count == 1 { "Lap" } else { "Laps" };
        ul.element("li")?.content(format_args!("{lap_count} {name}"))?;
    }

    let content = if race.host_pk.is_some() {
        format_args!("{}/{}", race.race_index + 1, race.race_count)
    } else {
        format_args!("#{}", race.race_index + 1)
    };
    ul.element("li")?.content(content)?;

    spectator_count::write(race.spectator_count, &mut ul)?;

    ul.element("li")?.content(timestamp::fmt("Started", race.start))?;
    ul.element("li")?.content(timestamp::fmt("Ended", race.end))?;

    let mut li = ul.element("li")?.children()?;
    let mut a = li.element("a")?;
    let href = format_args!("replays/{}.gkr", race.number);
    a.attribute("href")?.value(path_printer.print_storage_file(href))?;
    a.attribute("download")?.value(format_args!(
        "{} {} #{} [{}].gkr",
        race.end.strftime("%Y-%m-%d-%H-%M-%S"),
        if race.mode.is_race() { "Race" } else { "Battle" },
        race.number,
        race.version,
    ))?;
    a.content("\u{1f4be} Download replay")?;
    li.finish()?;

    ul.finish()
}

fn write_player_table(
    race: &mut Race,
    body: &mut Children<impl Write>,
    path_printer: &PathPrinter,
) -> Result {
    let mut table = body.element("table")?;
    table.attribute("class")?.value("players race-players")?;
    let mut table = table.children()?;

    race.karts.sort_unstable_by_key(|kart| kart.result_index);
    for (rank, kart) in race.karts.iter().enumerate() {
        write_kart_tr(race, rank, kart, &mut table, path_printer)?;
    }

    table.finish()
}

fn write_kart_tr(
    race: &Race,
    rank: usize,
    kart: &Kart,
    table: &mut Children<impl Write>,
    path_printer: &PathPrinter,
) -> Result {
    let mut tr = table.element("tr")?;
    tr.attribute("class")?.value(format_args!("team-{}", kart.team))?;
    let mut tr = tr.children()?;

    tr.element("td")?.content(Rank(rank))?;

    for player in &kart.players {
        let mut td = tr.element("td")?;
        if kart.players.len() == 1 {
            td.attribute("colspan")?.value(2)?;
        }
        let mut td = td.children()?;

        let mut a = td.element("a")?;
        let href = format_args!("players/{}", player.number);
        a.attribute("href")?.value(path_printer.print_page(href))?;
        a.content(player.name)?;

        td.finish()?;
    }

    let milliseconds = kart.result_time % 1000;
    let seconds = kart.result_time / 1000;
    let minutes = seconds / 60;
    let seconds = seconds % 60;
    let time = format_args!("{minutes:02}:{seconds:02}:{milliseconds:03}");
    tr.element("td")?.content(time)?;

    let point_diff = i32::from(kart.result_points) - i32::from(kart.points);
    tr.element("td")?.content(format_args!("{point_diff:+}"))?;

    if race.host_pk.is_some() {
        tr.element("td")?.content(format_args!("{} pts", kart.result_points))?;
    } else {
        tr.element("td")?.content(format_args!("{} MMR", kart.result_points))?;
    }

    for character in kart.characters {
        link::write("td", "rankings/characters", character, &mut tr, path_printer)?;
    }
    link::write("td", "rankings/karts", kart.kart, &mut tr, path_printer)?;
    link::write("td", "rankings/regions", kart.region, &mut tr, path_printer)?;
    link::write("td", "rankings/platforms", &kart.platform, &mut tr, path_printer)?;

    if let Some(host_pk) = race.host_pk {
        let role = if kart.client_pk == host_pk { "Host" } else { "" };
        tr.element("td")?.content(role)?;
    }

    let mut stat = |title, stat, suffix| -> Result {
        let mut td = tr.element("td")?;
        td.attribute("title")?.value(title)?;
        let stat = fmt::from_fn(move |f| match stat {
            Some(stat) => write!(f, "{stat}{suffix}"),
            None => write!(f, "?"),
        });
        td.content(stat)?;
        Ok(())
    };
    stat("Delayed frames", kart.delayed_frames, "")?;
    stat("Latency", kart.latency, " f")?;
    stat("Stability", kart.stability, "/64")?;

    tr.finish()
}

fn write_team_table(race: &Race, body: &mut Children<impl Write>) -> Result {
    let mut table = body.element("table")?;
    table.attribute("class")?.value("teams race-teams")?;
    let mut table = table.children()?;

    for (rank, team) in race.teams().iter().enumerate() {
        write_team_tr(race, rank, team, &mut table)?;
    }

    table.finish()
}

fn write_team_tr(
    race: &Race,
    rank: usize,
    team: &Team,
    table: &mut Children<impl Write>,
) -> Result {
    let mut tr = table.element("tr")?;
    tr.attribute("class")?.value(format_args!("team-{}", team.team))?;
    let mut tr = tr.children()?;

    tr.element("td")?.content(Rank(rank))?;

    let name = match team.team {
        0 => "Red",
        1 => "Blue",
        2 => "Green",
        _ => "Yellow",
    };
    tr.element("td")?.content(format_args!("{name} Team"))?;

    if race.host_pk.is_some() {
        tr.element("td")?.content(format_args!("{:+}", team.point_diff))?;

        tr.element("td")?.content(format_args!("{} pts", team.points))?;
    } else {
        tr.element("td")?.content(format_args!("{} pts", team.point_diff))?;
    }

    tr.finish()
}
