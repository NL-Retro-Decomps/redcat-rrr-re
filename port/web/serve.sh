#!/bin/sh
# Serve port/web/out at http://localhost:8080/redcat.html
#   serve.sh [port] [network]    e.g. serve.sh 8080 192.168.1.0/24
# Without a network only this computer can open it; with one, that network can too, and nobody else.
cd "$(dirname "$0")/out" && exec python3 -c '
import http.server, ipaddress, sys

port = int(sys.argv[1])
allowed = [ipaddress.ip_network(n) for n in ["127.0.0.0/8"] + sys.argv[2:]]


class Server(http.server.ThreadingHTTPServer):
    def verify_request(self, request, client):
        return any(ipaddress.ip_address(client[0]) in n for n in allowed)


host = "0.0.0.0" if len(allowed) > 1 else "127.0.0.1"
print("http://localhost:%d/redcat.html, open to %s" % (port, ", ".join(map(str, allowed))), flush=True)
try:
    Server((host, port), http.server.SimpleHTTPRequestHandler).serve_forever()
except KeyboardInterrupt:
    pass
' "${1:-8080}" ${2:+"$2"}
