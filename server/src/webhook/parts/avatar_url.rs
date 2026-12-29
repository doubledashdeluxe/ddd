use std::fmt::{Display, Formatter, Result};

pub struct AvatarUrl<'a> {
    pub base_url: &'a str,
}

impl Display for AvatarUrl<'_> {
    fn fmt(&self, f: &mut Formatter) -> Result {
        write!(f, "{}/icon.png", self.base_url)
    }
}
