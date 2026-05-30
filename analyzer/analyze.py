#!/usr/bin/env python3
import json
import sys
from collections import Counter
from datetime import datetime

LOG_PATH = "logs/honeypot.log"

def load_events():
    events = []
    try:
        with open(LOG_PATH) as f:
            for line in f:
                line = line.strip()
                if line:
                    try:
                        events.append(json.loads(line))
                    except json.JSONDecodeError:
                        continue
    except FileNotFoundError:
        print(f"[!] Log file not found: {LOG_PATH}")
        sys.exit(1)
    return events

def analyze(events):
    print(f"\n{'='*50}")
    print(f"  HONEYPOT REPORT — {len(events)} events")
    print(f"{'='*50}\n")

    ip_counts = Counter(e["src_ip"] for e in events)
    print("[ Top Attacker IPs ]")
    for ip, count in ip_counts.most_common(10):
        bar = "█" * min(count, 40)
        print(f"  {ip:<18} {bar} {count}")

    creds = [e["payload"] for e in events if e.get("event") == "CREDENTIAL"]
    if creds:
        print(f"\n[ Top Credentials Tried ({len(creds)} total) ]")
        for cred, count in Counter(creds).most_common(10):
            print(f"  {cred:<30} x{count}")

    print("\n[ Event Breakdown by Service ]")
    for service in ("SSH", "FTP"):
        svc_events = [e for e in events if e.get("service") == service]
        if svc_events:
            type_counts = Counter(e["event"] for e in svc_events)
            print(f"  {service}:")
            for etype, count in type_counts.most_common():
                print(f"    {etype:<16} {count}")

    print("\n[ Connection Timeline ]")
    hours = Counter()
    for e in events:
        if e.get("event") == "CONNECT":
            try:
                dt = datetime.fromisoformat(e["timestamp"])
                hours[dt.strftime("%Y-%m-%d %H:00")] += 1
            except ValueError:
                pass
    for hour in sorted(hours):
        bar = "▪" * hours[hour]
        print(f"  {hour}  {bar} {hours[hour]}")

    print(f"\n{'='*50}\n")

if __name__ == "__main__":
    events = load_events()
    analyze(events)
