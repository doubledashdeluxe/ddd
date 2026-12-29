use std::fmt::Display;

use serde::Serializer;

pub fn serialize_display<S: Serializer>(
    x: &impl Display,
    serializer: S,
) -> Result<S::Ok, S::Error> {
    serializer.collect_str(x)
}
