pub fn point_diff_width(point_diffs: impl Iterator<Item = Option<i32>>) -> usize {
    point_diffs
        .filter_map(|point_diff| point_diff.unwrap_or_default().unsigned_abs().checked_ilog10())
        .max()
        .map_or(1, |width| width + 2) as usize
}

pub fn points_width(points: impl Iterator<Item = u16>) -> usize {
    points.filter_map(u16::checked_ilog10).max().unwrap_or(0) as usize + 1
}

pub const fn rank_emoji(rank: usize) -> &'static str {
    match rank {
        0 => "\u{1f947}",
        1 => "\u{1f948}",
        2 => "\u{1f949}",
        3 => "4\u{fe0f}\u{20e3}",
        4 => "5\u{fe0f}\u{20e3}",
        5 => "6\u{fe0f}\u{20e3}",
        6 => "7\u{fe0f}\u{20e3}",
        _ => "8\u{fe0f}\u{20e3}",
    }
}

pub const fn team_emoji(team: u8) -> &'static str {
    match team {
        0 => "\u{2764}\u{fe0f}",
        1 => "\u{1f499}",
        2 => "\u{1f49a}",
        3 => "\u{1f49b}",
        4 => "\u{1fa77}",
        5 => "\u{1f90e}",
        6 => "\u{1fa75}",
        _ => "\u{1f49c}",
    }
}
