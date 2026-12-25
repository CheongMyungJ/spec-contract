from proto import *
for sid,rs in [("S5.14.1.13.1.6-01",["NVME-LGB-024","NVME-LGB-025"]),("S5.15.2.3-01",["NVME-IDL-001"]),("S5.14.1.16.1-04",["NVME-LGB-065"]),("S8.25-03",["NVME-FTC-032"]),("S5.27-03",["NVME-SEC-011"]),("S5.24-21",["NVME-SNC-023"]),("S5.14.1.16.2-07",["NVME-LGB-075"])]:
    print("\n@",sid,re.sub(r"\s+"," ",text[sid]["text"])[:520])
    for r in rs: print("  R",r,ears.sentence(p.reqs[r].raw)[:420],"\n    C",json.dumps(p.reqs[r].raw.get("contracts"),ensure_ascii=False)[:300],"\n    D",str(p.reqs[r].raw.get("derived"))[:260])
inv=p.inventory()["statements"]; secs={str(s["section"]) for s in inv}
bad=[r for r in json.load(open("out.json"))["refs"] if r[0]=="S" and not any(x==r[1:] or x.startswith(r[1:]+".") for x in secs)]
print("\nsection references whose target has no normative statement:",len(bad),"of",sum(r[0]=="S" for r in json.load(open("out.json"))["refs"]),bad[:20])
