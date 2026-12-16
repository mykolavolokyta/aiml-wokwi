from pathlib import Path
import json,sys
sys.path.insert(0,'tools')
from timing import extract

d=json.loads(Path("diagram.json").read_text())
parts={p["id"]:p["type"] for p in d["parts"]}
assert len(parts)==len(d["parts"])
links={frozenset([a,b]) for a,b,*_ in d["connections"]}
for pair in links:
    assert all(pin.split(":")[0] in set(parts)|{"$serialMonitor"} for pin in pair)
for pin,num in {"imu:SDA":8,"imu:SCL":9,"lcd:SDA":8,"lcd:SCL":9,
                "rfid:SDA":10,"rfid:MOSI":11,"rfid:SCK":12,"rfid:MISO":13,
                "ldr:AO":4,"pir:OUT":5,"r1:2":6,"logic:D0":16,"logic:D1":17,"logic:D2":"RX"}.items():
    assert frozenset([pin,f"esp:{num}"]) in links,pin
assert parts["rfid"]=="board-mfrc522"
print("PASS: component IDs and GPIO map")
# Artificial test fixture only. A pin toggles once per sample.
vcd = """$timescale 1 ns $end
$var wire 1 ! D0 $end
$enddefinitions $end
#0
0!
#1000
1!
#20001000
0!
#40001000
1!
"""
assert extract(vcd,"D0")==[0.001,20.001,40.001]
print("PASS: VCD time units, initial level and both edges")
