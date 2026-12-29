use std::fmt::Display;

use serde::Serialize;

use crate::ser;

#[derive(Serialize)]
pub struct Footer<T: Display> {
    #[serde(serialize_with = "ser::serialize_display")]
    pub text: T,
}
