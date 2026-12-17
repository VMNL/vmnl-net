# Contributing

Everyone taking part in the project follows the [Code of Conduct](CODE_OF_CONDUCT.md).

## Guides

- [Build](docs/build.md) to build, test, measure and document the library with its presets
- [Conventions](docs/conventions.md) to name, place and document your code, with the rules that clang-format and clang-tidy do not check
- [Quality](docs/quality.md) to know what the CI and clang-tidy check, which changes they stopped, and the technical debt
- [Testing](docs/testing.md) to write the tests and the benchmarks

## Layout

- `include/vmnl/net/`: the public headers, one per module
- `src/<module>/`: the sources and the private header of the module
- `tests/api/<module>/`: the tests of the public functions of each module
- `tests/internal/<module>/`: the tests of the containers and the pure internal functions
- `tests/faults/`: the tests of the system failures that no real run gives
- `bench/`: the benchmarks of each module
- `examples/`: the examples of the use cases
- `docs/`: the guides, the references, the research log, the architecture and the decision records
- `cmake/`: the CMake modules and the pkg-config template
- `tools/`: the scripts that compare and plot the benchmarks, merge, summarize and check the mutation reports, and print the docs to PDF, with the list of the reviewed equivalent mutants
- `.github/`: the workflows and the Dependabot configuration
- `.githooks/`: the hook that checks the commit messages

## Changes

The code must be clean and efficient, with the data structures and the algorithms that fit each problem.
A change to the public API comes with its Doxygen comments and its tests.
A use case that chains several calls gets an example in `examples/example_<module>_<feature>.c`.
A bug fix comes with a regression test, and a new feature with its benchmarks and the roadmap of the README updated.

## AI

AI tools are welcome, as long as the author reviews every line before shipping it and the code shows none of the usual patterns of generated code.
Using AI to make commits without taking the time to actively understand the project is pointless.
One push has one contributor, its author, with no AI co-author or trailer such as `Co-Authored-By`.

## Commits and Pull Requests

Commit messages follow [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/) as `<type>[optional scope]: <description>`, in the imperative, starting with a lowercase letter and without a final period.
The subject stays under 72 characters and the lines of the body under 80.
The types are `build`, `cicd`, `chore`, `docs`, `feat`, `fix`, `perf`, `refactor`, `style` and `test`, described in the [instructions of VMNL](https://github.com/VMNL/vmnl-graphics/blob/main/docs/INSTRUCTIONS.md#commit-type-usage-guidelines).
Before `1.0.0`, a new minor version may break the API, so breaking changes are not marked with `!`.

Install the hook that checks every message before the commit:

```sh
git config core.hooksPath .githooks
```

A pull request has a title in the format of a commit and a description of a few plain sentences, since it becomes the body of the merge commit.
It closes the issue of its feature with `Closes #N`, and the issue carries the milestone of the version and the labels.

## Issues

An issue has a title in the format of a commit, the labels of its type, its areas and its impacts, and the milestone of its version once it is planned.
Its description depends on who takes it:

- a feature or a change planned in a version describes its result in one sentence that starts with what it adds, like `Error codes for the failures of the network layer, named after errno: would block, interrupted, …`
- a task left to contributors, like a good first issue, explains its context in a paragraph, then lists the steps under `What to do:`, ends with the command that checks the result, and links the guides it relies on

A vulnerability is reported in private, as the [security policy](SECURITY.md) explains, never in an issue.

## Decisions and Research Log

A choice between several options gets a decision record in `docs/decisions/NNNN-<title>.md`, numbered after the last one.
A structuring choice is also listed at the end of the [architecture](docs/architecture.md).
A choice that waits for a version is proposed with at least two options, then decided at that version.
When a decision changes, its status becomes `accepted, revised on <date>`, and a `**Revised on <date>**` section at its end says what changed and why.
A line at the top of `**Option chosen**` points to this section.
A `**Completed on <date>**` section records what the implementation settled, and a `**Moved on <date>**` section the points that went to another decision.
A decision that a new one replaces gets the status `superseded by [NNNN](NNNN-<title>.md)`, and the new one `accepted, supersedes [NNNN](NNNN-<title>.md)`.
A status can add what the decision waits for, like the decision that settles its open point.

```markdown
# NNNN <Title>

- Date: <Month D, YYYY>
- Status: <proposed, to be decided for X.Y.Z | accepted>

**Context and problem**

<The problem, in a few sentences.>

**Options considered**

1. <Option>, like <a library that does it>.
2. <Option>.

**Option chosen**

<The option, or None yet, to be chosen before X.Y.Z.>

**Reason**

<Why, with the numbers of the measures.>

**Consequences accepted**

- <What the choice costs.>
```

A source that a choice relies on, like an RFC, a paper or the docs of a system call, gets an entry in the [research log](docs/watch.md), and the [references](docs/references.md) list the ones that guide a milestone.
The entry introduces the concept and keeps the raw answers of each system, with its version.
The numbers that motivate a choice stay in the decision, which links the entry.

```markdown
## <Title of the source>

> <Month D, YYYY>

- Status: <Planned | Tested | Adopted in <commit> | Deferred to X.Y.Z | Rejected>
- Source: [<Title>](<link>) by <author> (<venue>, <year>)

### Subject

<What the source says, in a few sentences.>

- What it changes: <What it means for the library>
- What I did: <What was done, with a link to the decision>
- Revised on <Month D, YYYY>: <What changed since>
```
