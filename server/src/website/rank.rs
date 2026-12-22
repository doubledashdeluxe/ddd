use std::fmt::{Display, Formatter, Result};

#[derive(Clone, Copy, Debug)]
pub struct Rank(pub usize);

impl Display for Rank {
    fn fmt(&self, f: &mut Formatter) -> Result {
        let mod10 = self.0 % 10;
        let mod100 = self.0 % 100;
        let suffix = match mod10 {
            0 if mod100 != 10 => "st",
            1 if mod100 != 11 => "nd",
            2 if mod100 != 12 => "rd",
            _ => "th",
        };
        write!(f, "{}{suffix}", self.0 + 1)
    }
}

#[cfg(test)]
mod tests {
    use crate::website::rank::Rank;

    #[test]
    fn fmt() {
        assert_eq!(Rank(0).to_string(), "1st");
        assert_eq!(Rank(1).to_string(), "2nd");
        assert_eq!(Rank(2).to_string(), "3rd");
        assert_eq!(Rank(3).to_string(), "4th");
        assert_eq!(Rank(10).to_string(), "11th");
        assert_eq!(Rank(11).to_string(), "12th");
        assert_eq!(Rank(12).to_string(), "13th");
        assert_eq!(Rank(13).to_string(), "14th");
        assert_eq!(Rank(20).to_string(), "21st");
        assert_eq!(Rank(21).to_string(), "22nd");
        assert_eq!(Rank(22).to_string(), "23rd");
        assert_eq!(Rank(23).to_string(), "24th");
    }
}
