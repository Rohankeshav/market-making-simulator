# Data directory

Downloaded Tardis.dev files land here (`data/tardis/...`). They are **not** committed.

Pin identity is size + SHA-256 in `python/mmsim/manifest.py`. See [docs/DATA.md](../docs/DATA.md).

```bash
PYTHONPATH=python python3 -m mmsim.download --days 2024-03-01
PYTHONPATH=python python3 -m mmsim.convert --day 2024-03-01 -o /tmp/2024-03-01.mmr
```
