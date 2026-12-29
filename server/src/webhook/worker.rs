use std::collections::HashMap;
use std::fmt::Write;
use std::fs;
use std::path::{Path, PathBuf};
use std::sync::Arc;
use std::sync::mpsc::Receiver;
use std::time::Duration;

use anyhow::Result;
use arc_swap::Cache;
use serde::{Deserialize, Serialize};
use ureq::http::{HeaderValue, Response};
use ureq::typestate::WithBody;
use ureq::{Agent, Body, RequestBuilder};

use crate::config::{Config, SharedConfig};
use crate::courses::{Courses, SharedCourses};
use crate::http;
use crate::result_ext::ResultExt;
use crate::rooms;
use crate::storage::{self, Stats};
use crate::util;
use crate::webhook::message::Message;
use crate::webhook::race::Race;
use crate::webhook::rooms::Rooms;

pub struct Worker {
    config: SharedConfig,
    courses: SharedCourses,
    message_receiver: Receiver<Message>,
    room_numbers: HashMap<u128, u64>,
    rooms_message_id_path: PathBuf,
    rooms_message_id: Option<String>,
    url_buf: String,
    buf: Vec<u8>,
    agent: Agent,
    rooms: Arc<rooms::Rooms>,
}

impl Worker {
    pub fn new(
        config: SharedConfig,
        courses: SharedCourses,
        message_receiver: Receiver<Message>,
        path: &Path,
        rooms: Arc<rooms::Rooms>,
    ) -> Self {
        let rooms_message_id_path = path.join("rooms-webhook-message-id");
        let rooms_message_id = fs::read_to_string(&rooms_message_id_path).ok();
        Self {
            config,
            courses,
            message_receiver,
            room_numbers: HashMap::new(),
            rooms_message_id_path,
            rooms_message_id,
            url_buf: String::new(),
            buf: vec![],
            agent: http::agent(),
            rooms,
        }
    }

    pub fn run(mut self) -> ! {
        let mut config = Cache::new(self.config.clone());
        let mut courses = Cache::new(self.courses.clone());
        loop {
            let mut message = self.message_receiver.recv().unwrap();

            let config = config.load();
            let courses = courses.load();

            match &mut message {
                Message::Race(race) => self.process_race(config, courses, race),
                Message::Stats(stats) => self.process_stats(config, stats),
            }
            .log_err();
        }
    }

    fn process_race(
        &mut self,
        config: &Config,
        courses: &Courses,
        race: &mut storage::Race,
    ) -> Result<()> {
        self.room_numbers.insert(race.room_id, race.room_number);

        let race = Race::new(courses, &config.name, &config.url, race);
        self.write(&race)?;

        let Some(webhook) = &config.discord_race_webhook else { return Ok(()) };

        self.send(|| self.agent.post(&webhook.0))?;

        Ok(())
    }

    fn process_stats(&mut self, config: &Config, stats: &Stats) -> Result<()> {
        let rooms = Rooms::new(&config.name, &config.url, stats, &self.room_numbers, &self.rooms);
        self.write(&rooms)?;

        let Some(webhook) = &config.discord_rooms_webhook else { return Ok(()) };

        if let Some(rooms_message_id) = &self.rooms_message_id {
            self.url_buf.clear();
            write!(&mut self.url_buf, "{}/messages/{rooms_message_id}", webhook.0)?;
            self.send(|| self.agent.patch(&self.url_buf))?;
        } else {
            let mut response = self.send(|| self.agent.post(&webhook.0).query("wait", "true"))?;

            let message = response.body_mut().read_to_string()?;
            let message: DiscordMessage = serde_json::from_str(&message)?;
            fs::write(&self.rooms_message_id_path, &message.id)?;
            self.rooms_message_id = Some(message.id);
        }

        Ok(())
    }

    fn write(&mut self, x: &impl Serialize) -> Result<()> {
        self.buf.clear();
        Ok(serde_json::to_writer(&mut self.buf, x)?)
    }

    fn send(&self, request: impl Fn() -> RequestBuilder<WithBody>) -> Result<Response<Body>> {
        Ok(util::retry(5, Duration::from_secs(1), || {
            request().content_type(HeaderValue::from_static("application/json")).send(&self.buf)
        })?)
    }
}

#[derive(Debug, Deserialize)]
struct DiscordMessage {
    id: String,
}
