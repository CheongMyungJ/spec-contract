I added the request to `requirements/write-protection-state.md` as a new section, "보호된 동안 읽기 내용 지키기". I also added links to it from `read-verify.md`, `permanent-protection-scan.md` and the index in `README.md`. A developer can work from requirements/ alone. Anything that depends on your answers is marked **확인 필요** with a temporary behaviour they can build against for now.

**What the new section says (settled now)**
- **Covered period:** protection is fully in effect once applied (step 3, before the success CQE). The guarantee lasts until the namespace goes back to No Write Protect (000b). Moving between protected states doesn't break it. Reset, power loss, firmware activation and detach/reattach don't end it either.
- **What stays the same:** every successful Read of the same LBA with the same PRACT value returns the same data, metadata and PI bytes, from any controller at any time. Failed Reads (BDh fill, Namespace Not Ready, etc.) don't break the rule. A block the drive can't be sure is unchanged is returned as Unrecovered Read Error, not as success.
- **Internal moves:** GC, wear leveling, background recovery and the periodic scan switch to the new location only after confirming the copy is identical.
- **Protection time and failures:** no steps are added to applying protection, the 10-second limit stays, and the failure conditions are unchanged. Any extra work is done in the background after success.
- **Hash:** the SSD doesn't compute or store it. No new command, log or Identify field.

**Questions for the product owner**

1. **What does "not one bit changes" mean in practice?** ECC can occasionally miscorrect and return wrong data as success, so a literal guarantee is impossible.
   - (a) Keep the current error-rate spec with no new mechanism.
   - (b) After protection succeeds, store an internal check value per block in the background and turn mismatches into Read failures. If (b), what error rate is the target? (Temporary: a block counts as unchanged if it passes the drive's own ECC and internal CRC.)
2. **Is it acceptable for a golden image to become unreadable?** A failed Read technically doesn't break the request. But the 30-day scan and rewrite only covers Permanent Write Protect (011b). Data left long-term in Write Protect (001b) or Write Protect Until Power Cycle (010b) can become unreadable, and the chance of a miscorrection rises. Should the scan cover 001b and 010b too? (Temporary: no, same as today.)
3. **Write Protect Until Power Cycle:** when a power cycle turns it back to 000b, does that count as "protection released"? Or should these images be told to use only 001b or 011b? (Temporary: it counts as released.)
4. **What counts as "the content"?** I treated it as data, metadata and PI together, compared under the same PRACT value. If you hash only the data, the metadata/PI part can be dropped.
5. **Firmware:** downgrading to an older firmware that doesn't know this rule could break the guarantee. Should a commit/activate to such a version be rejected while a namespace is protected? That would be a new failure condition, though only for firmware commands.
6. **Does "same protection time" mean exactly as long as now, or within the current 10-second limit?** Step 2 ("write the cache to non-volatile media") is ambiguous on two points: whether mapping info must reach media too, and whether memory held up by the power-loss protection circuit counts as written. Defining it like the existing write-completion rule (mapping on media; protected memory doesn't count) would make the guarantee safer after sudden power loss. It could also make applying protection slower, and more likely to hit the 10-second Internal Error. Which takes priority?
7. **Some Reads fail on only some servers** (reservation conflict, ANA Inaccessible, DULBE=1 on unallocated blocks), so a full read for hashing can't complete there. Is it enough to note in the product docs that hashing servers must avoid these conditions (e.g. DULBE=0)?

When I have your answers, I'll replace the **확인 필요** markers with the decided behaviour.
