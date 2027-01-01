#!/bin/sh
# Double-click on a Mac. Keep this window open while you view the site.
cd "$(dirname "$0")"
(sleep 1; open http://localhost:8000) &
python3 -m http.server 8000 --bind 127.0.0.1
