#!/bin/sh
# Sets the online world's server (server.cpp) up on a fresh Ubuntu or Debian machine, as a service that starts with the
# machine and restarts if it stops. Run as root, with the three files it is built from beside this one:
#
#     scp server/server.cpp server/setup.sh host/netwire.h host/monocypher.cpp host/monocypher.h root@SERVER:/root/jet2/
#     ssh root@SERVER sh /root/jet2/setup.sh
#
# Run again with newer files to update it: the world (who sprayed what, the pictures, the bans) is kept.
#
# It runs as a user of its own with rights to nothing but its world, in /var/lib/jet2, on UDP port 52277.
# NAME and MOTD may be given:   NAME="Tokyo-to" MOTD="Welcome." sh setup.sh
set -e
PORT=${PORT:-52277}
NAME=${NAME:-Tokyo-to}
MOTD=${MOTD:-}
here=$(cd "$(dirname "$0")" && pwd)

command -v g++ >/dev/null || { apt-get update && apt-get install -y g++; }
build=$(mktemp -d)
mkdir -p "$build/server" "$build/host"
cp "$here/server.cpp" "$build/server/"
cp "$here/netwire.h" "$here/monocypher.cpp" "$here/monocypher.h" "$build/host/"
g++ -O2 -std=c++17 -o "$build/jet2-server" "$build/server/server.cpp" "$build/host/monocypher.cpp" -lpthread

id jet2 >/dev/null 2>&1 || useradd --system --no-create-home --shell /usr/sbin/nologin jet2
install -d -o jet2 -g jet2 -m 750 /var/lib/jet2
systemctl stop jet2-server 2>/dev/null || true
install -m 755 "$build/jet2-server" /usr/local/bin/jet2-server
rm -rf "$build"

cat > /etc/systemd/system/jet2-server.service <<EOF
[Unit]
Description=Jet2 online world
After=network-online.target
Wants=network-online.target

[Service]
User=jet2
ExecStart=/usr/local/bin/jet2-server --port $PORT --name "$NAME" --motd "$MOTD" --data /var/lib/jet2
Restart=always
RestartSec=2
TimeoutStopSec=10
NoNewPrivileges=true
ProtectSystem=strict
ProtectHome=true
PrivateTmp=true
ReadWritePaths=/var/lib/jet2
MemoryMax=500M

[Install]
WantedBy=multi-user.target
EOF

# "jet2 who", "jet2 kick Bot*" and the rest of the console's commands (jet2 help), to the running server
cat > /usr/local/bin/jet2 <<'EOF2'
#!/bin/sh
[ $# -gt 0 ] || set -- help
exec /usr/local/bin/jet2-server --data /var/lib/jet2 --command "$*"
EOF2
chmod 755 /usr/local/bin/jet2

systemctl daemon-reload
systemctl enable --now jet2-server
# the firewall, where there is one
if command -v ufw >/dev/null && ufw status | grep -q "Status: active"; then ufw allow $PORT/udp; fi
sleep 1
systemctl --no-pager --lines=5 status jet2-server || true
echo
echo "Done. Its log:  journalctl -u jet2-server -f"
echo "The log's first line has the server's key. In a game's jsrf.ini:"
echo "    server=$(hostname -I | awk '{print $1}'):$PORT"
echo "    serverkey=(the key)"
echo "Its console, as root on this machine: jet2 who, jet2 kick NAME (or Bot* for every bot), jet2 help"
echo "Admins: the log names each player's key as they join; put yours on a line of /var/lib/jet2/admins.txt and within a"
echo "minute /kick NAME, /ban NAME and the rest (/help) work from the game's chat. Bans are kept in bans.txt beside it."
