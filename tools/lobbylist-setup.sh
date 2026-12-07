#!/bin/sh
# Sets the list of public games (lobbylist.py) up on a fresh Ubuntu or Debian server, as a service that starts with
# the machine and restarts if it stops. Run as root, with lobbylist.py beside this file:
#
#     scp tools/lobbylist.py tools/lobbylist-setup.sh root@SERVER:/root/
#     ssh root@SERVER sh /root/lobbylist-setup.sh
#
# It runs as a user of its own with no rights to anything, on port 52280 (TCP).
set -e
PORT=52280
here=$(dirname "$0")

command -v python3 >/dev/null || { apt-get update && apt-get install -y python3; }
id jet2list >/dev/null 2>&1 || useradd --system --no-create-home --shell /usr/sbin/nologin jet2list
install -d /opt/jet2pc-list
install -m 644 "$here/lobbylist.py" /opt/jet2pc-list/lobbylist.py

cat > /etc/systemd/system/jet2pc-list.service <<EOF
[Unit]
Description=Jet2PC list of public games
After=network-online.target
Wants=network-online.target

[Service]
User=jet2list
ExecStart=/usr/bin/python3 /opt/jet2pc-list/lobbylist.py --port $PORT
Restart=always
RestartSec=2
NoNewPrivileges=true
ProtectSystem=strict
ProtectHome=true
PrivateTmp=true
MemoryMax=200M

[Install]
WantedBy=multi-user.target
EOF

systemctl daemon-reload
systemctl enable --now jet2pc-list
# the firewall, where there is one
if command -v ufw >/dev/null && ufw status | grep -q "Status: active"; then ufw allow $PORT/tcp; fi
sleep 1
systemctl --no-pager --lines=3 status jet2pc-list || true
echo
echo "Done. In jsrf.ini:  lobby=http://$(hostname -I | awk '{print $1}'):$PORT"
