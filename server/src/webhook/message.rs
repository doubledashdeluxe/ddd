use crate::storage::{Race, Stats};

pub enum Message {
    Race(Race),
    Stats(Stats),
}
