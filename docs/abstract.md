## D41SY

Meet `d41sy`, just a friendly little flower growing quietly in your neighborhood.
Except this garden isn't your backyard. It's buried deep inside Ring 0 of your OS.

`d14sy` is a custom-built, skeleton Windows 10 kernel-level rootkit crafted purely
for educational warfare. Operating at the 'highest' level of system privilege,
kernel rootkits hold the 'ultimate' keys to the operating world. Capable of blinding
antivirus engines, hiding malicious processes, and rewirting tthe rules of the OS itself.

In this talk, we're pulling back the curtain on the dark art of kernel-mode stealth.
We'll dissect `d41sy`'s architecture block by block to see how modern rootkits actually operate
under the hood and explore the brutal recent roadblocks they face from various mitigations:
- PatchGuard (Kernel Level Patch Protection)
- DSE (Driver Signature Enforcement)
- EDR/AV (Antiviruses and auxiliary monitoring tools)
- Mitigations (DEP, ASLR, CFG...)
