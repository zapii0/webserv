#!/usr/bin/env python3
import os

status = os.environ.get("QUERY_STRING", "code=200").replace("code=", "", 1)
try:
    code = int(status)
except ValueError:
    code = 200

print("Status: %d Test status\r\nContent-Type: text/plain\r\n\r\n" % code)
print("CGI test fixture returned HTTP status %d." % code)
