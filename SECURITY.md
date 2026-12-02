# Security Policy

## Supported versions

Only the latest release gets security fixes. Fixes are not backported to older releases,
so please update to the latest version.

| Version         | Supported |
| --------------- | --------- |
| latest release  | yes       |
| older releases  | no        |

## Reporting a vulnerability

Please do not report security problems in public issues, pull requests or discussions.

Report them privately with GitHub's private vulnerability reporting instead:
open the [Security tab](https://github.com/jhtrace/uni-algo/security) and click
**Report a vulnerability**, or go directly to
[the report form](https://github.com/jhtrace/uni-algo/security/advisories/new).

A useful report includes:

- the version or commit you tested
- the function or functions involved and the input that triggers the problem
  (a short program or a hex dump of the input is ideal)
- what happens, for example a crash, an out-of-bounds read or write, ill-formed output,
  or a hang, and the compiler, flags and sanitizer output if you have them

## What to expect

- You will get a reply within 7 days confirming that the report was received.
- Once the problem is confirmed, the fix is developed in a private advisory and released
  as a new version, usually within 30 days, depending on how complex the fix is.
- The fix comes with a test that fails without it, like every other bug fix.
- When the fix is released, the advisory is published, and you are credited unless you prefer not to be.

If the problem turns out not to be a security issue, you will be asked to open a normal issue instead.

## Scope

uni-algo is designed to never produce ill-formed UTF-8/16/32 and to never read or write out of bounds,
whatever the input (see [doc/SAFE_LAYER.md](doc/SAFE_LAYER.md)). Anything that breaks this through the
public API is a security issue, for example a crash, undefined behavior or memory corruption on some input,
ill-formed output, or a hang or very slow processing on crafted input.

Results that differ from the Unicode Standard but are well-formed are normal bugs and can be
reported in [issues](https://github.com/jhtrace/uni-algo/issues).
