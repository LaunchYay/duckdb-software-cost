#define DUCKDB_EXTENSION_MAIN

#include "software_cost_extension.hpp"

#include "duckdb/catalog/default/default_table_functions.hpp"

namespace duckdb {

namespace {

struct SoftwareMacro {
	DefaultTableMacro macro;
	const char *description;
	const char *example;
};

// The functions are table macros over read_json, so DuckDB itself fetches the answers (through httpfs, or through the
// browser in DuckDB-Wasm). Nothing is asked before a query uses one of them.
// clang-format off
const SoftwareMacro SOFTWARE_MACROS[] = {
{{DEFAULT_SCHEMA, "software_kinds", {nullptr}, {{nullptr, nullptr}}, R"(
SELECT k.kind, k.name, k."is" AS description, k.tools, k.page
FROM (
  SELECT unnest(kinds) AS k
  FROM read_json('https://skiptherest.com/api/kinds', format = 'unstructured',
    columns = {kinds: 'STRUCT(kind VARCHAR, name VARCHAR, "is" VARCHAR, tools INTEGER, page VARCHAR)[]'})
)
)"},
 "Lists the kinds of software that can be compared, with the number of tools in each",
 "SELECT kind, tools FROM software_kinds();"},
{{DEFAULT_SCHEMA, "software_tools", {"kind", nullptr}, {{nullptr, nullptr}}, R"(
SELECT t.tool, t.name, of_kind AS kind, t.page
FROM (
  SELECT k.kind AS of_kind, unnest(k."all") AS t
  FROM (
    SELECT unnest(kinds) AS k
    FROM read_json('https://skiptherest.com/api/kinds?kind=' || url_encode(kind), format = 'unstructured',
      columns = {kinds: 'STRUCT(kind VARCHAR, "all" STRUCT(tool VARCHAR, name VARCHAR, page VARCHAR)[])[]'})
  )
)
)"},
 "Lists the tools of one kind of software",
 "SELECT tool, name FROM software_tools('small-crm');"},
{{DEFAULT_SCHEMA, "software_cost", {"tool", "people", nullptr}, {{nullptr, nullptr}}, R"(
SELECT r.tool, r.name,
  regexp_extract(r.filename, '&people=([0-9]+)', 1)::INTEGER AS people,
  r.costs->>'plan' AS plan,
  (r.costs->>'a_month')::DOUBLE AS a_month,
  (r.costs->>'a_year')::DOUBLE AS a_year,
  upper(r.costs->>'currency') AS currency,
  r.costs->>'says' AS says,
  r.costs->>'$.seen_at[0].page' AS price_from,
  (r.costs->>'$.seen_at[0].seen')::DATE AS seen,
  r.page
FROM read_json(
  flatten(list_transform(
    from_json(CASE WHEN json_type(to_json(tool)) = 'ARRAY' THEN to_json(tool) ELSE json_array(tool) END, '["VARCHAR"]'),
    lambda t: list_transform(
      from_json(CASE WHEN json_type(to_json(people)) = 'ARRAY' THEN to_json(people) ELSE json_array(people) END, '["INTEGER"]'),
      lambda n: 'https://skiptherest.com/api/cost?tool=' || url_encode(t) || '&people=' || n::VARCHAR))),
  format = 'unstructured', filename = true,
  columns = {tool: 'VARCHAR', name: 'VARCHAR', page: 'VARCHAR', costs: 'JSON'}) r
)"},
 "What a tool costs for a number of people, with the page that shows the price and the day it was last seen there. Both arguments take one value or a list",
 "SELECT name, people, plan, a_month, currency FROM software_cost('pipedrive', [1, 5, 20]);"},
{{DEFAULT_SCHEMA, "software_fit", {"kind", "people", nullptr}, {{nullptr, nullptr}}, R"(
SELECT place, t->>'tool' AS tool, t->>'name' AS name,
  coalesce(t->>'$.costs.says', t->>'costs') AS says,
  coalesce(t->>'$.costs.plan', t->>'plan') AS plan,
  coalesce(t->>'$.costs.seen_at[0].page', t->>'price_from') AS price_from,
  coalesce(t->>'$.costs.seen_at[0].seen', t->>'seen')::DATE AS seen,
  t->>'page' AS page
FROM (
  SELECT unnest(list_concat("first", coalesce(others_that_fit, []))) AS t,
    generate_subscripts(list_concat("first", coalesce(others_that_fit, [])), 1) AS place
  FROM read_json('https://skiptherest.com/api/find?kind=' || url_encode(kind) || '&people=' || people::VARCHAR,
    format = 'unstructured', columns = {"first": 'JSON[]', others_that_fit: 'JSON[]'})
)
ORDER BY place
)"},
 "The tools of one kind that fit a number of people, in the order of Skip The Rest, with what each costs",
 "SELECT place, name, says, seen FROM software_fit('small-crm', 6);"},
};
// clang-format on

void LoadInternal(ExtensionLoader &loader) {
	loader.SetDescription("What online software costs for a team of a given size, from the free API of Skip The Rest");
	for (auto &entry : SOFTWARE_MACROS) {
		auto info = DefaultTableFunctionGenerator::CreateTableMacroInfo(entry.macro);
		FunctionDescription description;
		for (auto parameter = entry.macro.parameters; *parameter; parameter++) {
			description.parameter_names.emplace_back(*parameter);
		}
		description.description = entry.description;
		description.examples.emplace_back(entry.example);
		info->descriptions.push_back(std::move(description));
		loader.RegisterFunction(*info);
	}
}

} // namespace

void SoftwareCostExtension::Load(ExtensionLoader &loader) {
	LoadInternal(loader);
}

std::string SoftwareCostExtension::Name() {
	return "software_cost";
}

std::string SoftwareCostExtension::Version() const {
#ifdef EXT_VERSION_SOFTWARE_COST
	return EXT_VERSION_SOFTWARE_COST;
#else
	return "";
#endif
}

} // namespace duckdb

extern "C" {

DUCKDB_CPP_EXTENSION_ENTRY(software_cost, loader) {
	duckdb::LoadInternal(loader);
}
}
