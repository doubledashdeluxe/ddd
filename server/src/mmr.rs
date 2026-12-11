use std::fmt::{Display, Formatter, Result};

use serde::{Deserialize, Serialize};
use skillratings::weng_lin::WengLinRating;

#[derive(Clone, Copy, Debug, Default, Serialize, Deserialize)]
pub struct Mmr(pub WengLinRating);

impl Mmr {
    pub fn mmr(&self) -> u16 {
        let rating = self.0.uncertainty.mul_add(-3.0, self.0.rating);
        ((rating + 25.0) * 120.0).clamp(0.0, 9999.0) as u16
    }
}

impl Display for Mmr {
    fn fmt(&self, f: &mut Formatter) -> Result {
        self.mmr().fmt(f)
    }
}

pub fn mmr(mmrs: impl IntoIterator<Item = u16>) -> u16 {
    let mut count = 0;
    let sum: u32 = mmrs.into_iter().map(u32::from).inspect(|_| count += 1).sum();
    sum.checked_div(count).unwrap_or(0) as u16
}
