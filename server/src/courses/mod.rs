pub use crate::courses::course::Course;

use std::collections::HashMap;
use std::fs;
use std::io::ErrorKind;
use std::ops::Deref;
use std::path::Path;
use std::sync::Arc;

use anyhow::Result;
use arc_swap::ArcSwap;
use log::info;

use crate::base64;
use crate::dir_entry;

mod course;
mod courses;

#[derive(Debug)]
pub struct Courses(HashMap<[u8; 32], Course>);

impl Courses {
    pub fn read(path: Option<&Path>) -> Result<Self> {
        let mut courses = Self::default();
        let path = path.unwrap_or_else(|| "run".as_ref());
        let path = path.join("courses");
        info!("Courses path: {}", path.display());
        let entries = match fs::read_dir(&path) {
            Err(e) if e.kind() == ErrorKind::NotFound => {
                info!("{} not found, using default courses only", path.display());
                return Ok(courses);
            }
            r => r?,
        };
        for entry in entries {
            let entry = entry?;

            let name: String = dir_entry::extract_json_stem(&entry, "course")?;

            let name_courses: Vec<Course> = dir_entry::read_json(&entry, "course")?;
            for mut course in name_courses {
                course.name.clone_from(&name);
                if courses.0.insert(course.hash, course).is_some() {
                    anyhow::bail!("duplicate course {}", entry.file_name().display());
                }
            }
        }
        Ok(courses)
    }
}

impl Default for Courses {
    fn default() -> Self {
        let courses = courses::COURSES;
        for courses in courses {
            for [(n0, _, _), (n1, _, _)] in courses.array_windows() {
                assert!(n0 <= n1, "{n1} should go before {n0}");
            }
        }
        let courses = courses
            .iter()
            .flat_map(|courses| courses.iter())
            .copied()
            .map(|(name, author, hash)| {
                let hash = base64::decode(hash).unwrap();
                (hash, Course { name: name.to_owned(), author: author.to_owned(), hash })
            })
            .collect();
        Self(courses)
    }
}

impl Deref for Courses {
    type Target = HashMap<[u8; 32], Course>;

    fn deref(&self) -> &HashMap<[u8; 32], Course> {
        &self.0
    }
}

pub type SharedCourses = Arc<ArcSwap<Courses>>;
