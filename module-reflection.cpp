// Imports the module with reflection on and maps reflected tables, which GCC 16
// cannot do without gcc-module-reflection.patch. Exits 0 on pass.
import std;
import sqlite_orm;
using namespace sqlite_orm;

struct [[= "user"_orm_name]] user_row {
    [[= primary_key()]] std::int64_t id;
    std::string lang;
    [[= default_value(7)]] int level;
    std::optional<std::string> nick;
};

struct setting_row {
    int scope;
    std::int64_t owner;
    std::string key;
    std::string value;
};

int main() {
    const std::string path = "module-reflection.db";
    std::filesystem::remove(path);
    auto open = [&] {
        return make_storage(path, connection_control{.open_forever = true}, make_pragma_tables(),
            make_table<user_row>(),
            make_table<setting_row>(primary_key(&setting_row::scope, &setting_row::owner, &setting_row::key)));
    };
    {
        auto db = open();
        db.sync_schema();
        db.replace(user_row{39, "ja", 3, std::nullopt});
        db.replace(setting_row{0, 39, "song", "miku"});
        db.replace(setting_row{0, 39, "song", "luka"});
    }
    auto db = open();
    bool in_sync = std::ranges::all_of(db.sync_schema_simulate(true),
        [](const auto& r) { return r.second == sync_schema_result::already_in_sync; });
    auto rows = db.get_all<setting_row>(where(c(&setting_row::owner) == 39));
    // The patched definitions: the pragma tables, by their listed columns
    auto columns = db.get_all<table_info>(from(pragma_table_info("user")));
    auto hidden = db.get_all<table_xinfo>(from(pragma_table_xinfo("user")));
    bool ok = in_sync && rows.size() == 1 && rows.at(0).value == "luka"
           && db.get<user_row>(39).lang == "ja" && !db.get<user_row>(39).nick
           && columns.size() == 4 && columns.at(0).name == "id" && columns.at(0).pk == 1
           && columns.at(2).dflt_value == "7" && hidden.size() == 4 && hidden.at(3).name == "nick";
    std::println("in_sync={} rows={} columns={} ok={}", in_sync, rows.size(), columns.size(), ok);
    return ok ? 0 : 1;
}
