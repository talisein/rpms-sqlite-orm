// Numbers in SQL text must not depend on the global locale, nor lose digits,
// which they do without number-to-chars.patch. Exits 0 on pass.
#include <sqlite_orm/sqlite_orm.h>
#include <iostream>
#include <limits>
#include <locale>
using namespace sqlite_orm;

// As in de_DE, but it needs no installed locale
struct german : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
    char do_thousands_sep() const override { return '.'; }
    std::string do_grouping() const override { return "\3"; }
};

struct row {
    int id;
    int n;
    double x;
    bool b;
};

int failures = 0;

template<class T>
void expect(const char* what, const T& expected, const T& found) {
    if (!(expected == found)) {
        ++failures;
        std::cout << what << ": expected " << expected << ", found " << found << "\n";
    }
}

int main() try {
    constexpr double pi = 3.14159265358979;
    std::locale::global(std::locale{std::locale::classic(), new german});
    {
        std::ostringstream probe;
        probe << 5000 << " " << 1.5;
        expect<std::string>("the locale", "5.000 1,5", probe.str());
    }

    auto db = make_storage("", make_table("row",
        make_column("id", &row::id, primary_key()),
        make_column("n", &row::n, default_value(5000), check(in(&row::n, std::vector<int>{5000, 1234567, -1000}))),
        make_column("x", &row::x, default_value(pi), check(c(&row::x) > 1.5)),
        make_column("b", &row::b, default_value(true))));
    db.open_forever();
    db.sync_schema();
    db.insert(into<row>(), columns(&row::id), values(std::make_tuple(1)));
    const auto r = db.get<row>(1);
    expect("DEFAULT 5000", 5000, r.n);
    expect("DEFAULT pi", pi, r.x);
    expect("DEFAULT true", true, r.b);
    db.replace(row{2, 1234567, 2.0, false});
    db.replace(row{3, -1000, 2.0, false});
    const auto rejects = [&](const row& bad) {
        try {
            db.replace(bad);
        } catch (const std::system_error&) {
            return true;
        }
        return false;
    };
    expect("CHECK n rejects 5", true, rejects({4, 5, 2.0, false}));
    expect("CHECK x rejects 1.4", true, rejects({4, 5000, 1.4, false}));

    db.pragma.user_version(1234567);
    expect("user_version", 1234567, db.pragma.user_version());
    db.pragma.user_version(std::numeric_limits<int>::min());
    expect("the lowest user_version", std::numeric_limits<int>::min(), db.pragma.user_version());
    db.pragma.busy_timeout(5000);
    expect("busy_timeout", 5000, db.pragma.busy_timeout());
    expect<std::string>("integrity_check(1000)", "ok", db.pragma.integrity_check(1000).at(0));
    expect("a bound number", 1, db.count<row>(where(c(&row::n) == 5000)));

    std::cout << (failures ? "FAILED" : "ok") << "\n";
    return failures ? 1 : 0;
} catch (const std::exception& e) {
    std::cout << "FAILED: " << e.what() << "\n";
    return 1;
}
