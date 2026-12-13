// House Mei kiosk v0.1.1 — STNGRID1 application transport.
key SPARKLES_UUID = NULL_KEY;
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
confirm()
{
    phase = 4;
    prompt("Submit " + operation + " for " + (string)target + "?",["Submit","Cancel"]);
}
sendRequest()
{
    if (SPARKLES_UUID == NULL_KEY) { llOwnerSay("Configure Sparkles avatar UUID."); clear(); return; }
    requestId = llGenerateKey();
    string roleValue = "-";
    if (role != NULL_KEY) roleValue = (string)role;
    llInstantMessage(SPARKLES_UUID,"STNGRID1|" + (string)requestId
        + "|@house_mei|" + operation + "|" + (string)target + "," + roleValue);
    llOwnerSay("Request " + (string)requestId + " sent; await Sparkles private IM receipt. Outcome unverified.");
    clear();
}
default
{
    state_entry()
    {
        channel = -1000000 - (integer)llFrand(1000000000.0);
        listener = llListen(channel,"",llGetOwner(),"");
        clear();
        llSetText("House Mei Administration\nTouch to administer",<1.0,1.0,1.0>,1.0);
        llOwnerSay("Kiosk object UUID: " + (string)llGetKey());
    }
    touch_start(integer count)
    {
        if (llDetectedKey(0) != llGetOwner()) return;
        if (phase != 0) { llOwnerSay("Finish or cancel the current request."); return; }
        phase = 1;
        prompt("House Mei administration — owner only",
            ["Membership","Roles","Member Roles","Invite","Assign","Remove","Cancel"]);
    }
    listen(integer ch,string name,key id,string message)
    {
        if (ch != channel || id != llGetOwner() || phase == 0) return;
        if (message == "Cancel") { clear(); return; }
        if (phase == 4 && message == "Submit") { sendRequest(); return; }
        if (phase == 1)
        {
            integer index = llListFindList(["Membership","Roles","Member Roles","Invite","Assign","Remove"],[message]);
            if (index < 0) return;
            operation = llList2String(["membership","roles","member_roles","invite","assign","remove"],index);
            if (operation == "roles") { target = llGetOwner(); confirm(); return; }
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
            else confirm();
        }
        else if (phase == 3)
        {
            message = llToLower(llStringTrim(message,STRING_TRIM));
            if (!validUUID(message)) { entry("Invalid UUID. Enter role UUID, or Cancel."); return; }
            role = (key)message;
            confirm();
        }
    }
    timer()
    {
        if (llGetUnixTime() >= deadline)
        {
            llOwnerSay("Kiosk input expired. Nothing submitted.");
            clear();
        }
    }
    changed(integer change)
    {
        if (change & CHANGED_OWNER) llResetScript();
    }
    on_rez(integer parameter) { llResetScript(); }
}
