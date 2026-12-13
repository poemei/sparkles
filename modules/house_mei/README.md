# House Mei 0.1.1

Independent application module. Requires SL 0.4.12 for STNGRID1 object ingress. Existing group notices retain their four-field format; reserved @module destination dispatches to sparkles.<module>.sl.object. The application envelope fields are request ID, @module, operation, body (canonical target UUID,comma,role UUID or -). No new wire identifier. The SL dispatcher supplies object and owner UUID from simulator-originated IM and sends a private receipt to the owner. The ABI service is trusted in-process; no caller identity is supplied by Core, so no administrative mutations or authoritative reads are enabled.

Configure Sparkles avatar UUID in LSL; configure the disabled-by-default House Mei policy separately. Explicit admin, kiosk object/owner, group and operation permissions are required. No real group administrative operations are implemented by this increment. Authorized requests return unverified; missing permissions fail closed. Receipt delivery remains unverified. The bounded transaction ledger has 64 entries per activation. No configuration is overwritten by installation.

Verification: make clean all test in each module; operator tests separately. No live deployment performed.

## 0.1.2
With SL 0.4.13, authorized membership requests use the existing GroupMemberData capability through a correlated read-only service. No invitation is triggered by this lookup. The dispatcher waits at most 60 seconds (or the configured shorter timeout); unavailable, incomplete and timed-out responses are unverified. Roles and mutations remain unavailable. Source only; native and simulator verification outstanding.
