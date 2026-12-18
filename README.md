# ntypes

This is `ntypes`, an implementation of complex types in **C** language.

> [!NOTE]
>
> These libraries aren't a replace for any kind of type, nor standard library. I just wanted to
> create a common structured data/API for all my C projects without requiring to reimplement
> (or `wget`'ing) the same workflow.
>
> Note that this project was also built on my free time, with my undergrad CS knowledge. Don't take
> it serious.

## Building

This project was built on WSL environment, so, _UNIX-like_ compatible tools will be required:
- `C` code compiler (using `gcc`);
- `C` standard library (for `src` inner calls);
- `make` tool (for recipe building).

### Compile

The libraries output can be built with the `build` recipe:
```sh
make build
```

It'll create the `out` directory, compile library source into `out/lib<LIB NAME>.so.<LIB VERSION>`
and create a `out/lib<LIB NAME>.so` symlink pointing to to the actual shared object. By default,
`CC` (used as **C compiler**) fallback to `gcc` if not set, but can be overwrite by using
`CC=<OTHER COMPILER>` after `make` command.

This compile process depends on a `versions/<LIB NAME>.txt` file containing the version string for
the target library. If the version file doesn't exists/is empty, the process fails at `Makefile`
scope.

### Tests

Tests are also done by using C environment. They're identified as `tests/<LIB NAME>.c` and placed
at `out/test-<LIB NAME>` path after compilation. They can be built with:
```sh
make tests
```

There **MUST BE ONE** test file for **EACH LIBRARY** where the `<LIB NAME>` is satisfied,
otherwise, the `make` call **can** fail.

## License

This project is under the [MIT license](./LICENSE)!
