use std::fmt::{Display, Formatter, Result};

pub struct RoomName {
    pub room_number: Option<u64>,
    pub has_host: bool,
}

impl Display for RoomName {
    fn fmt(&self, f: &mut Formatter) -> Result {
        let name = if self.has_host { "Personal" } else { "Worldwide" };
        if let Some(room_number) = self.room_number {
            write!(f, "{name} Room #{room_number}")
        } else {
            write!(f, "{name} Room #?")
        }
    }
}
