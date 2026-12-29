use std::fmt::{Display, Formatter, Result};

pub struct RoomUrl<'a> {
    pub base_url: &'a str,
    pub room_number: u64,
}

impl Display for RoomUrl<'_> {
    fn fmt(&self, f: &mut Formatter) -> Result {
        write!(f, "{}/rooms/{}", self.base_url, self.room_number)
    }
}
