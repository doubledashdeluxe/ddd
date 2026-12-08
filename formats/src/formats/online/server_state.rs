use crate::array_type::ArrayType;
use crate::complex_data_type::ComplexDataType;
use crate::enum_type::EnumType;
use crate::formats::online::common::*;
use crate::simple_data_type::SimpleDataType;
use crate::struct_type::StructType;
use crate::unit_type::UnitType;

pub fn server_state() -> impl ComplexDataType {
    EnumType::new("ServerState")
        .with_variant("Server", server_state_server()) // Compatible
        .with_variant("Update", server_state_update()) // Compatible
        .with_variant("Mode", server_state_mode())
        .with_variant("Pack", server_state_pack())
        .with_variant("Room", server_state_room())
        .with_variant("Team", server_state_team())
        .with_variant("Poll", server_state_poll())
        .with_variant("Race", server_state_race())
}

pub fn server_state_server() -> impl ComplexDataType {
    let update_version: SimpleDataType<u8> = SimpleDataType::new();
    let reserved: SimpleDataType<u8> = SimpleDataType::new();
    let protocol_version: SimpleDataType<u16> = SimpleDataType::new();
    let version_element: SimpleDataType<u8> = SimpleDataType::new();
    let version = ArrayType::new(version_element, 0, MAX_VERSION_LENGTH);
    StructType::new("ServerStateServer") // Compatible
        .with_field("update_version", update_version)
        .with_field("reserved", reserved)
        .with_field("protocol_version", protocol_version)
        .with_field("version", version)
        .with_field("server_identity", server_identity())
}

pub fn server_identity() -> impl ComplexDataType {
    EnumType::new("ServerIdentity")
        .with_variant("Unspecified", server_identity_unspecified()) // Compatible
        .with_variant("Specified", server_identity_specified())
}

pub fn server_identity_unspecified() -> impl ComplexDataType {
    StructType::new("ServerIdentityUnspecified") // Compatible
}

pub fn server_identity_specified() -> impl ComplexDataType {
    let course_count: SimpleDataType<u16> = SimpleDataType::new();
    let motd_element: SimpleDataType<u8> = SimpleDataType::new();
    let motd = ArrayType::new(motd_element, 0, MAX_MOTD_LENGTH);
    let player_count: SimpleDataType<u16> = SimpleDataType::new();
    StructType::new("ServerIdentitySpecified")
        .with_field("course_count", course_count)
        .with_field("motd", motd)
        .with_field("player_count", player_count)
}

pub fn server_state_update() -> impl ComplexDataType {
    StructType::new("ServerStateUpdate") // Compatible
        .with_field("server_update_state", server_update_state())
}

pub fn server_update_state() -> impl ComplexDataType {
    EnumType::new("ServerUpdateState")
        .with_variant("Info", server_update_state_info())
        .with_variant("Data", server_update_state_data())
}

pub fn server_update_state_info() -> impl ComplexDataType {
    let size: SimpleDataType<u32> = SimpleDataType::new();
    let changelog_element: SimpleDataType<u8> = SimpleDataType::new();
    let changelog = ArrayType::new(changelog_element, 0, MAX_UPDATE_CHANGELOG_LENGTH);
    StructType::new("ServerUpdateStateInfo")
        .with_field("size", size)
        .with_field("changelog", changelog)
}

pub fn server_update_state_data() -> impl ComplexDataType {
    let index: SimpleDataType<u16> = SimpleDataType::new();
    let chunk_element: SimpleDataType<u8> = SimpleDataType::new();
    let chunk = ArrayType::new(chunk_element, UPDATE_CHUNK_SIZE, UPDATE_CHUNK_SIZE);
    StructType::new("ServerUpdateStateData").with_field("index", index).with_field("chunk", chunk)
}

pub fn server_state_mode() -> impl ComplexDataType {
    let modes = ArrayType::new(server_mode(), MODE_INDEX_COUNT, MODE_INDEX_COUNT);
    StructType::new("ServerStateMode").with_field("modes", modes)
}

pub fn server_mode() -> impl ComplexDataType {
    let mmr: SimpleDataType<u16> = SimpleDataType::new();
    let mmrs = ArrayType::new(mmr, MIN_CLIENT_PLAYER_COUNT, MAX_CLIENT_PLAYER_COUNT);
    let player_count: SimpleDataType<u16> = SimpleDataType::new();
    StructType::new("ServerMode").with_field("mmrs", mmrs).with_field("player_count", player_count)
}

pub fn server_state_pack() -> impl ComplexDataType {
    let pack_index: SimpleDataType<u8> = SimpleDataType::new();
    let player_count: SimpleDataType<u16> = SimpleDataType::new();
    let format_player_count: SimpleDataType<u16> = SimpleDataType::new();
    let format_player_counts = ArrayType::new(format_player_count, FORMAT_COUNT, FORMAT_COUNT);
    StructType::new("ServerStatePack")
        .with_field("mode_index", mode_index())
        .with_field("pack_index", pack_index)
        .with_field("player_count", player_count)
        .with_field("format_player_counts", format_player_counts)
}

pub fn server_state_room() -> impl ComplexDataType {
    StructType::new("ServerStateRoom").with_field("server_room_state", server_room_state())
}

pub fn server_room_state() -> impl ComplexDataType {
    EnumType::new("ServerRoomState")
        .with_variant("Main", server_room_state_main())
        .with_variant("Error", UnitType)
}

pub fn server_room_state_main() -> impl ComplexDataType {
    let karts = ArrayType::new(server_kart(), 0, MAX_ROOM_KART_COUNT);
    let spectator_count: SimpleDataType<u16> = SimpleDataType::new();
    let pack_course_count: SimpleDataType<u8> = SimpleDataType::new();
    let pack_hash_element: SimpleDataType<u8> = SimpleDataType::new();
    let pack_hash = ArrayType::new(pack_hash_element, 32, 32);
    let room_nonce_element: SimpleDataType<u8> = SimpleDataType::new();
    let room_nonce = ArrayType::new(room_nonce_element, 16, 16);
    let room_code: SimpleDataType<u64> = SimpleDataType::new();
    let spectating_counter: SimpleDataType<u32> = SimpleDataType::new();
    let spectating: SimpleDataType<u8> = SimpleDataType::new();
    let continuing: SimpleDataType<u8> = SimpleDataType::new();
    StructType::new("ServerRoomStateMain")
        .with_field("karts", karts)
        .with_field("spectator_count", spectator_count)
        .with_field("mode_index", mode_index())
        .with_field("pack_course_count", pack_course_count)
        .with_field("pack_hash", pack_hash)
        .with_field("room_nonce", room_nonce)
        .with_field("room_code", room_code)
        .with_field("spectating_counter", spectating_counter)
        .with_field("spectating", spectating)
        .with_field("options", server_room_options())
        .with_field("continuing", continuing)
}

pub fn server_room_options() -> impl ComplexDataType {
    EnumType::new("ServerRoomOptions")
        .with_variant("RaceOptions", room_options_race())
        .with_variant("BattleOptions", room_options_battle())
}

pub fn server_kart() -> impl ComplexDataType {
    let local: SimpleDataType<u8> = SimpleDataType::new();
    let players = ArrayType::new(server_player(), MIN_KART_PLAYER_COUNT, MAX_KART_PLAYER_COUNT);
    let mmr: SimpleDataType<u16> = SimpleDataType::new();
    let points: SimpleDataType<u16> = SimpleDataType::new();
    StructType::new("ServerKart")
        .with_field("local", local)
        .with_field("players", players)
        .with_field("mmr", mmr)
        .with_field("points", points)
}

pub fn server_player() -> impl ComplexDataType {
    let index: SimpleDataType<u8> = SimpleDataType::new();
    let name_element: SimpleDataType<u8> = SimpleDataType::new();
    let name = ArrayType::new(name_element, PLAYER_NAME_LENGTH, PLAYER_NAME_LENGTH);
    StructType::new("ServerPlayer").with_field("index", index).with_field("name", name)
}

pub fn server_state_team() -> impl ComplexDataType {
    StructType::new("ServerStateTeam").with_field("server_team_state", server_team_state())
}

pub fn server_team_state() -> impl ComplexDataType {
    EnumType::new("ServerTeamState")
        .with_variant("Main", server_team_state_main())
        .with_variant("Error", UnitType)
}

pub fn server_team_state_main() -> impl ComplexDataType {
    let team: SimpleDataType<u8> = SimpleDataType::new();
    let teams = ArrayType::new(team, 2, MAX_ROOM_KART_COUNT);
    let entry_index: SimpleDataType<u8> = SimpleDataType::new();
    let continuing: SimpleDataType<u8> = SimpleDataType::new();
    StructType::new("ServerTeamStateMain")
        .with_field("teams", teams)
        .with_field("entry_index", entry_index)
        .with_field("continuing", continuing)
}

pub fn server_state_poll() -> impl ComplexDataType {
    StructType::new("ServerStatePoll").with_field("server_poll_state", server_poll_state())
}

pub fn server_poll_state() -> impl ComplexDataType {
    EnumType::new("ServerPollState")
        .with_variant("Pending", server_poll_state_pending())
        .with_variant("Ready", server_poll_state_ready())
        .with_variant("Error", UnitType)
}

pub fn server_poll_state_pending() -> impl ComplexDataType {
    let match_index: SimpleDataType<u8> = SimpleDataType::new();
    let kart_index: SimpleDataType<u8> = SimpleDataType::new();
    let kart_indices = ArrayType::new(kart_index, 0, MAX_ROOM_KART_COUNT);
    StructType::new("ServerPollStatePending")
        .with_field("match_index", match_index)
        .with_field("kart_indices", kart_indices)
}

pub fn server_poll_state_ready() -> impl ComplexDataType {
    let match_index: SimpleDataType<u8> = SimpleDataType::new();
    let karts = ArrayType::new(server_poll_kart(), 2, MAX_ROOM_KART_COUNT);
    let selected_kart_index: SimpleDataType<u8> = SimpleDataType::new();
    StructType::new("ServerPollStateReady")
        .with_field("match_index", match_index)
        .with_field("karts", karts)
        .with_field("selected_kart_index", selected_kart_index)
}

pub fn server_poll_kart() -> impl ComplexDataType {
    let kart_index: SimpleDataType<u8> = SimpleDataType::new();
    let start_index: SimpleDataType<u8> = SimpleDataType::new();
    let character_ids = ArrayType::new(character_id(), KART_CHARACTER_COUNT, KART_CHARACTER_COUNT);
    let swapped: SimpleDataType<u8> = SimpleDataType::new();
    let course_index: SimpleDataType<u8> = SimpleDataType::new();
    StructType::new("ServerPollKart")
        .with_field("kart_index", kart_index)
        .with_field("start_index", start_index)
        .with_field("character_ids", character_ids)
        .with_field("kart_id", kart_id())
        .with_field("swapped", swapped)
        .with_field("course_index", course_index)
}

pub fn server_state_race() -> impl ComplexDataType {
    StructType::new("ServerStateRace").with_field("server_race_state", server_race_state())
}

pub fn server_race_state() -> impl ComplexDataType {
    EnumType::new("ServerRaceState")
        .with_variant("Main", server_race_state_main())
        .with_variant("Error", UnitType)
}

pub fn server_race_state_main() -> impl ComplexDataType {
    let match_index: SimpleDataType<u8> = SimpleDataType::new();
    let frame: SimpleDataType<u16> = SimpleDataType::new();
    let client_frame: SimpleDataType<u16> = SimpleDataType::new();
    let kart_flags: SimpleDataType<u8> = SimpleDataType::new();
    let karts = ArrayType::new(server_race_kart(), 0, MAX_ROOM_KART_COUNT);
    let end_frame: SimpleDataType<u16> = SimpleDataType::new();
    let results = ArrayType::new(server_result(), 0, MAX_ROOM_KART_COUNT);
    StructType::new("ServerRaceStateMain")
        .with_field("match_index", match_index)
        .with_field("frame", frame)
        .with_field("client_frame", client_frame)
        .with_field("kart_flags", kart_flags)
        .with_field("karts", karts)
        .with_field("end_frame", end_frame)
        .with_field("results", results)
}

pub fn server_race_kart() -> impl ComplexDataType {
    let kart_frame: SimpleDataType<u16> = SimpleDataType::new();
    let input: SimpleDataType<u16> = SimpleDataType::new();
    let inputs = ArrayType::new(input, MIN_KART_PLAYER_COUNT, MAX_KART_PLAYER_COUNT);
    let driver: SimpleDataType<u8> = SimpleDataType::new();
    let pos_x: SimpleDataType<i16> = SimpleDataType::new();
    let pos_y: SimpleDataType<i16> = SimpleDataType::new();
    let pos_z: SimpleDataType<i16> = SimpleDataType::new();
    let angle: SimpleDataType<i8> = SimpleDataType::new();
    let vel_x: SimpleDataType<i16> = SimpleDataType::new();
    let vel_z: SimpleDataType<i16> = SimpleDataType::new();
    let item_frame: SimpleDataType<u16> = SimpleDataType::new();
    let item_frames = ArrayType::new(item_frame, KART_CHARACTER_COUNT, KART_CHARACTER_COUNT);
    let item_ids = ArrayType::new(item_id(), KART_CHARACTER_COUNT, KART_CHARACTER_COUNT);
    let item_event_counter: SimpleDataType<u8> = SimpleDataType::new();
    let item_events = ArrayType::new(item_event(), 0, MAX_ITEM_EVENT_COUNT);
    let hit_counter: SimpleDataType<u16> = SimpleDataType::new();
    let hit_kind: SimpleDataType<u8> = SimpleDataType::new();
    let hit_kart: SimpleDataType<u8> = SimpleDataType::new();
    let battle_counter: SimpleDataType<u16> = SimpleDataType::new();
    let battle_state: SimpleDataType<u8> = SimpleDataType::new();
    let lap: SimpleDataType<u8> = SimpleDataType::new();
    let time: SimpleDataType<u32> = SimpleDataType::new();
    StructType::new("ServerRaceKart")
        .with_field("kart_frame", kart_frame)
        .with_field("inputs", inputs)
        .with_field("driver", driver)
        .with_field("pos_x", pos_x)
        .with_field("pos_y", pos_y)
        .with_field("pos_z", pos_z)
        .with_field("angle", angle)
        .with_field("vel_x", vel_x)
        .with_field("vel_z", vel_z)
        .with_field("item_frames", item_frames)
        .with_field("item_ids", item_ids)
        .with_field("item_event_counter", item_event_counter)
        .with_field("item_events", item_events)
        .with_field("hit_counter", hit_counter)
        .with_field("hit_kind", hit_kind)
        .with_field("hit_kart", hit_kart)
        .with_field("battle_counter", battle_counter)
        .with_field("battle_state", battle_state)
        .with_field("lap", lap)
        .with_field("time", time)
}

pub fn server_result() -> impl ComplexDataType {
    let kart_index: SimpleDataType<u8> = SimpleDataType::new();
    let time: SimpleDataType<u32> = SimpleDataType::new();
    let points: SimpleDataType<u16> = SimpleDataType::new();
    StructType::new("ServerResult")
        .with_field("kart_index", kart_index)
        .with_field("result_time", time)
        .with_field("points", points)
}

pub const MAX_MOTD_LENGTH: usize = 99;
pub const MAX_UPDATE_CHANGELOG_LENGTH: usize = 255;
pub const UPDATE_CHUNK_SIZE: usize = 1024;
pub const FORMAT_COUNT: usize = 4;
