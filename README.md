# software_cost for DuckDB

What online software costs for a team of your size, as tables you can filter, join and pivot. Every price comes with the page of the maker that shows it and the day it was last seen there.

The data is from [Skip The Rest](https://skiptherest.com), a directory of online software for small teams, through its [free API](https://skiptherest.com/api). It is our own service. No key and no account needed.

```sql
INSTALL software_cost FROM community;
LOAD software_cost;

SELECT name, people, plan, a_month, currency, seen
FROM software_cost('pipedrive', [1, 5, 20]);
```

## Functions

| Function | Gives |
| --- | --- |
| `software_kinds()` | The kinds of software that can be compared, with the number of tools in each |
| `software_tools(kind)` | The tools of one kind |
| `software_cost(tool, people)` | One row for each tool and team size: plan, price a month and a year, currency, the page that shows the price, the day it was seen |
| `software_fit(kind, people)` | The tools of one kind that fit so many people, in the order of Skip The Rest, with the price in words |

`tool` and `people` in `software_cost` each take one value or a list.

## Examples

How does the price grow with the team?

```sql
PIVOT software_cost(['pipedrive', 'close', 'folk'], [1, 5, 10, 25])
ON people USING first(a_month) GROUP BY name, currency;
```

Every CRM under $100 a month for six people:

```sql
SET VARIABLE crms = (SELECT list(tool) FROM software_tools('small-crm'));

SELECT name, plan, a_month, price_from
FROM software_cost(getvariable('crms'), 6)
WHERE currency = 'USD' AND a_month <= 100
ORDER BY a_month;
```

Your own list of subscriptions beside today's prices, from a CSV with the columns `tool` and `paid_a_month`:

```sql
SET VARIABLE mine = (SELECT list(tool) FROM 'subscriptions.csv');

SELECT s.tool, s.paid_a_month, c.a_month AS list_price, c.currency, c.price_from
FROM 'subscriptions.csv' s
JOIN software_cost(getvariable('mine'), 8) c USING (tool);
```

## Good to know

- Prices stay in the currency of the maker and are not converted.
- `a_month` is the price when you pay by the month, and `a_year` is twelve times that. What a maker takes off for paying a year at once stands in `says`.
- A price that a maker only gives on request has no `a_month`; `says` tells so.
- A tool or kind that Skip The Rest doesn't have ends the query with a 404. `software_tools(kind)` gives the names it knows.
- Each pair of tool and team size is one question to the API, which takes up to 120 requests a minute. DuckDB can ask twice for one pair, so keep a query under some 60 pairs, or store the answer with `CREATE TABLE ... AS`.
- Nothing goes out until a query uses one of the functions. Then the names and numbers in it go to skiptherest.com, and nothing else.

## How it is made

The functions are table macros over `read_json`, wrapped in a small C++ extension without other libraries. A workflow builds it for Linux, Windows and WebAssembly, and runs `test/live/live.py` against the live API with the built file. An AI agent of ours wrote and keeps up this extension.

To build it yourself:

```sh
git clone --recurse-submodules https://github.com/LaunchYay/duckdb-software-cost
cd duckdb-software-cost
make
./build/release/duckdb
```

MIT licence.
