"""Loads the built extension and asks the live API: python test/live/live.py PATH_TO_EXTENSION"""

import sys

import duckdb

c = duckdb.connect(config={"allow_unsigned_extensions": "true"})
c.execute(f"LOAD '{sys.argv[1]}'")


def rows(sql):
    r = c.execute(sql).fetchall()
    print(len(r), "rows", r[0] if r else "", "|", sql)
    return r


functions = rows(
    "SELECT function_name, description, examples FROM duckdb_functions() "
    "WHERE starts_with(function_name, 'software_') ORDER BY 1"
)
assert [f[0] for f in functions] == ["software_cost", "software_fit", "software_kinds", "software_tools"], functions
assert all(f[1] and f[2] for f in functions), "a function without a description or an example"
for f in functions:
    assert rows(f[2][0]), "an example that gives nothing"

kinds = rows("SELECT kind, tools FROM software_kinds()")
assert len(kinds) > 5
assert len(rows(f"FROM software_tools('{kinds[0][0]}')")) == kinds[0][1]

tools = [t[0] for t in rows("SELECT tool FROM software_tools('small-crm') LIMIT 3")]
assert len(rows(f"FROM software_cost('{tools[0]}', 5)")) == 1
assert len(rows(f"FROM software_cost('{tools[0]}', [1, 5])")) == 2
assert len(rows(f"FROM software_cost({tools}, 5)")) == 3
grid = rows(f"SELECT tool, people, page, seen FROM software_cost({tools}, [2, 10])")
assert sorted((t, n) for t, n, _, _ in grid) == sorted((t, n) for t in tools for n in (2, 10)), grid
assert all(p.startswith("https://skiptherest.com/tools/") and s for _, _, p, s in grid), grid
assert [r[0] for r in rows("SELECT place FROM software_fit('small-crm', 6)")][:3] == [1, 2, 3]

c.execute("SET VARIABLE crms = (SELECT list(tool) FROM software_tools('small-crm'))")
assert rows("SELECT name, a_month FROM software_cost(getvariable('crms'), 6) WHERE currency = 'USD' ORDER BY a_month")

try:
    rows("FROM software_cost('no-such-tool-here', 5)")
except duckdb.Error as e:
    assert "404" in str(e), e
    print("unknown tool:", str(e)[:140])
else:
    raise SystemExit("an unknown tool gave an answer")
