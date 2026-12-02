use std::cmp::Ordering;
use std::fmt::{Display, Formatter, Result};
use std::ops::{AddAssign, SubAssign};

use crate::website::counter_ranking::counter::Counter;

#[derive(Clone, Copy, Debug, Default)]
pub struct Mean {
    sum: u64,
    count: u64,
}

impl Mean {
    const fn mean(&self) -> f64 {
        if self.count == 0 {
            0.0
        } else {
            let sum = self.sum as f64;
            let count = self.count as f64;
            sum / count
        }
    }
}

impl Display for Mean {
    fn fmt(&self, f: &mut Formatter) -> Result {
        write!(f, "{:.2}", self.mean())
    }
}

impl PartialEq for Mean {
    fn eq(&self, other: &Self) -> bool {
        self.mean() == other.mean()
    }
}

impl Eq for Mean {}

impl PartialOrd for Mean {
    fn partial_cmp(&self, other: &Self) -> Option<Ordering> {
        Some(self.cmp(other))
    }
}

impl Ord for Mean {
    fn cmp(&self, other: &Self) -> Ordering {
        self.mean().total_cmp(&other.mean())
    }
}

impl AddAssign<u64> for Mean {
    fn add_assign(&mut self, rhs: u64) {
        self.sum += rhs;
        self.count += 1;
    }
}

impl SubAssign<u64> for Mean {
    fn sub_assign(&mut self, rhs: u64) {
        self.sum -= rhs;
        self.count -= 1;
    }
}

impl Counter for Mean {
    const TOTAL: &str = "Average";
}
