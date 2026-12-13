# House Mei 0.1.1

Independent application module. Requires SL 0.4.12 for STNGRID1 object ingress. Existing group notices retain their four-field format; reserved @module destination dispatches to sparkles.<module>.sl.object. The application envelope fields are request ID, @module, operation, body (canonical target UUID,comma,role UUID or -). No new wire identifier. The SL dispatcher supplies object and owner UUID from simulator-originated IM and sends a private receipt to the owner. The ABI service is trusted in-process; no caller identity is supplied by Core, so no administrative mutations or authoritative reads are enabled.

Configure Sparkles avatar UUID in LSL; configure the disabled-by-default House Mei policy separately. Explicit admin, kiosk object/owner, group and operation permissions are required. No real group administrative operations are implemented by this increment. Authorized requests return unverified; missing permissions fail closed. Receipt delivery remains unverified. The bounded transaction ledger has 64 entries per activation. No configuration is overwritten by installation.

Verification: make clean all test in each module; operator tests separately. No live deployment performed.

## 0.1.2
With SL 0.4.13, authorized membership requests use the existing GroupMemberData capability through a correlated read-only service. No invitation is triggered by this lookup. The dispatcher waits at most 60 seconds (or the configured shorter timeout); unavailable, incomplete and timed-out responses are unverified. Roles and mutations remain unavailable. Source only; native and simulator verification outstanding.

## 0.1.3
SL 0.4.14 implements read-only GroupRoleDataRequest/Reply (Low 371/372), correlated by simulator agent/group/request UUID and aggregated by distinct role UUID. House Mei returns role names and UUIDs only after a complete reply. Maximum 16 roles and 383 response bytes; overflow is unverified, not partial success. SL and House Mei must be updated together (receipt buffer changed). LSL unchanged. Mutations and individual member roles still unavailable. Tests added; native execution outstanding.

## 0.1.4
Requires SL 0.4.15. Role result buffer increased to 5000 bytes; complete verified lists are sent in numbered, line-bounded IMs. The decoder accepts length-delimited role names without a trailing NUL, matching viewer string semantics. Added decode diagnostics and queue backpressure. Both modules must be updated together. LSL unchanged. Native and live tests pending.

## 0.1.5
Human-directed managed scope: House, Domme and subbbie, identified by their operator-observed UUIDs. Verified generic role discovery remains unchanged in SL 0.4.15; House Mei filters its own output by UUID and rejects configuration or assign/remove authorization outside that scope. Explicit existing role and administrator permissions are still required for mutation authorization; mutation services remain unimplemented. Existing installed configuration is preserved; if it contains any other role entries, remove those before activating this release or configuration fails closed. LSL unchanged. Added offline regression cases; execution and live verification outstanding.

## 0.1.6
Public enrollment increment requires SL 0.4.16. The separately supplied House_Mei_Public_Kiosk.lsl accepts public touches and sends the visitor UUID to a pinned administrator-owned kiosk service. Membership is checked before an invitation is queued; verified members receive a private IM. Touch requests are deduplicated for 20 seconds. Invitation delivery remains unverified. Public role menu and tag mutation/readback are not yet implemented. Existing admin kiosk retained. Source only, build/live testing outstanding.

## Public tag increment
SL 0.4.19 and House Mei 0.1.10 implement individual tag add/remove, correlated complete role-member pair readback, and public kiosk v0.1.4. Set the kiosk object's group to House Mei; residents must activate that group to see the local menu. This is a UI hint, not an authorization check; backend independently checks membership and kiosk pins. No automatic removal of other roles. Source only, live verification outstanding. Role pair roster limited to 20,000 unique pairs; incomplete or inconsistent readback is unverified. No new wire identifier.
