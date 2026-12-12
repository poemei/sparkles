// House Mei administrator kiosk v0.1.0 — local preview only.
// No live transport contract exists in SL v0.4.11 for House Mei requests.
integer channel;
integer listener;
integer phase;
integer deadline;
string operation;
key target;
key role;
key requestId;

integer validUUID(string value)
{
    if (llStringLength(value) != 36 || (key)value == NULL_KEY) return FALSE;
    integer i;
    for (i = 0; i < 36; ++i)
    {
        string c = llGetSubString(value,i,i);
        if (i == 8 || i == 13 || i == 18 || i == 23)
        {
            if (c != "-") return FALSE;
        }
        else if (llSubStringIndex("0123456789abcdef",c) == -1) return FALSE;
    }
    return TRUE;
}
clear()
{
    phase = 0;
    operation = "";
    target = NULL_KEY;
    role = NULL_KEY;
    requestId = NULL_KEY;
    llSetTimerEvent(0.0);
}
prompt(string message, list buttons)
{
    deadline = llGetUnixTime() + 60;
    llSetTimerEvent(1.0);
    llDialog(llGetOwner(),message,buttons,channel);
}
entry(string message)
{
    deadline = llGetUnixTime() + 60;
    llSetTimerEvent(1.0);
    llTextBox(llGetOwner(),message,channel);
}
preview()
{
    phase = 4;
    requestId = llGenerateKey();
    llOwnerSay("LOCAL PREVIEW ONLY | Request " + (string)requestId
        + "\nOperation: " + operation
        + "\nObject: " + (string)llGetKey()
        + "\nOwner: " + (string)llGetOwner()
        + "\nTarget: " + (string)target
        + "\nRole: " + (string)role
        + "\nNo request submitted; no administrative outcome verified.");
    prompt("Preview complete. Live House Mei transport is unavailable.",["Done","Cancel"]);
}
default
{
    state_entry()
    {
        channel = -1000000 - (integer)llFrand(1000000000.0);
        listener = llListen(channel,"",llGetOwner(),"");
        clear();
        llSetText("House Mei Administration\nLocal preview only",<1.0,1.0,1.0>,1.0);
        llOwnerSay("Kiosk object UUID: " + (string)llGetKey());
    }
    touch_start(integer count)
    {
        if (llDetectedKey(0) != llGetOwner()) return;
        if (phase != 0) { llOwnerSay("Finish or cancel the current preview."); return; }
        phase = 1;
        prompt("House Mei administration — local preview only",
            ["Membership","Roles","Member Roles","Invite","Assign","Remove","Cancel"]);
    }
    listen(integer ch,string name,key id,string message)
    {
        if (ch != channel || id != llGetOwner() || phase == 0) return;
        if (message == "Cancel" || (phase == 4 && message == "Done")) { clear(); return; }
        if (phase == 1)
        {
            integer index = llListFindList(["Membership","Roles","Member Roles","Invite","Assign","Remove"],[message]);
            if (index < 0) return;
            operation = llList2String(["membership","roles","member_roles","invite","assign","remove"],index);
            if (operation == "roles") { target = llGetOwner(); preview(); return; }
            phase = 2;
            entry("Enter target avatar UUID, or Cancel.");
        }
        else if (phase == 2)
        {
            message = llToLower(llStringTrim(message,STRING_TRIM));
            if (!validUUID(message)) { entry("Invalid UUID. Enter target avatar UUID, or Cancel."); return; }
            target = (key)message;
            if (operation == "assign" || operation == "remove")
            {
                phase = 3;
                entry("Enter configured role UUID, or Cancel.");
            }
            else preview();
        }
        else if (phase == 3)
        {
            message = llToLower(llStringTrim(message,STRING_TRIM));
            if (!validUUID(message)) { entry("Invalid UUID. Enter role UUID, or Cancel."); return; }
            role = (key)message;
            preview();
        }
    }
    timer()
    {
        if (llGetUnixTime() >= deadline)
        {
            llOwnerSay("Local kiosk preview expired. Nothing submitted.");
            clear();
        }
    }
    changed(integer change)
    {
        if (change & CHANGED_OWNER) llResetScript();
    }
    on_rez(integer parameter) { llResetScript(); }
}
