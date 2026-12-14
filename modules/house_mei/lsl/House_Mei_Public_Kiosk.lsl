// House Mei combined terminal v0.1.5
// Administrator identity is the actual touching avatar, never group membership.
// Install as the only terminal script; do not run the legacy admin script alongside it.
// Set object group to House Mei. Active group is a UI hint only;
// Sparkles independently verifies actual membership before any mutation.
string SPARKLES_NAME = "MsSparkles Resident";
key ADMIN = "c6fd0e08-3e70-4c6c-b4d5-c115e63a4134";
key agent;
integer adminChannel;
integer phase;
integer deadline;
string operation;
key target;
key role;
key requestId;
key lookup;
integer channel;
list visitors;
list expiry;
list names = ["House","Domme","Subbie"];
list roles = ["c9ba3560-5982-fcbd-8b3b-0b77b5066525","14501a6d-dd54-b704-aeda-66482de5be8c","f84ba861-e373-3af6-5d8d-5f0f491183dd"];
send(key visitor,string op,string extra)
{
    llInstantMessage(agent,"STNGRID1|"+(string)llGenerateKey()+"|@house_mei|"+op+"|"+(string)visitor+extra);
}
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
    
}
prompt(string message, list buttons)
{
    deadline = llGetUnixTime() + 60;
    
    llDialog(ADMIN,message,buttons,adminChannel);
}
entry(string message)
{
    deadline = llGetUnixTime() + 60;
    
    llTextBox(ADMIN,message,adminChannel);
}
confirm()
{
    phase = 4;
    prompt("Submit " + operation + " for " + (string)target + "?",["Submit","Cancel"]);
}
sendRequest()
{
    if (agent == NULL_KEY) { llRegionSayTo(ADMIN,0,"Configure Sparkles avatar UUID."); clear(); return; }
    requestId = llGenerateKey();
    string roleValue = "-";
    if (role != NULL_KEY) roleValue = (string)role;
    llInstantMessage(agent,"STNGRID1|" + (string)requestId
        + "|@house_mei|" + operation + "|" + (string)target + "," + roleValue);
    llRegionSayTo(ADMIN,0,"Request " + (string)requestId + " sent; await Sparkles private IM receipt. Outcome unverified.");
    clear();
}

adminInput(string message)
{
    if(phase == 0 || llGetOwner() != ADMIN) return;
        if (message == "Cancel") { clear(); return; }
        if (phase == 4 && message == "Submit") { sendRequest(); return; }
        if (phase == 1)
        {
            integer index = llListFindList(["Membership","Roles","Member Roles","Invite","Assign","Remove"],[message]);
            if (index < 0) return;
            operation = llList2String(["membership","roles","member_roles","invite","assign","remove"],index);
            if (operation == "roles") { target = ADMIN; confirm(); return; }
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
default
{
    state_entry()
    {
        llSetText("House Mei\nTouch to join or manage tags",<1,1,1>,1);
        channel=-1000000-(integer)llFrand(1000000000.0);
        llListen(channel,"",NULL_KEY,"");
        adminChannel=channel-1;
        llListen(adminChannel,"",ADMIN,"");
        clear();
        lookup=llRequestUserKey(SPARKLES_NAME);
        llSetTimerEvent(10);
    }
    dataserver(key q,string data){if(q==lookup)agent=(key)data;}
    touch_start(integer n)
    {
        integer i;
        for(i=0;i<n;++i){
            key v=llDetectedKey(i);
            if(agent==NULL_KEY){llRegionSayTo(v,0,"Sparkles is not resolved. Try again.");lookup=llRequestUserKey(SPARKLES_NAME);}
            else if(v==ADMIN && llGetOwner()==ADMIN){
                if(phase!=0)llRegionSayTo(v,0,"Finish or cancel your current administrative request.");
                else{
                    phase=1;
                    prompt("House Mei administration",["Membership","Roles","Member Roles","Invite","Assign","Remove","Cancel"]);
                }
            }
            else if(llSameGroup(v)&&llList2Key(llGetObjectDetails(llGetKey(),[OBJECT_GROUP]),0)!=NULL_KEY){
                integer j=llListFindList(visitors,[v]);
                if(j<0&&llGetListLength(visitors)<32){visitors += [v];expiry += [llGetUnixTime()+60];}
                else if(j>=0)expiry=llListReplaceList(expiry,[llGetUnixTime()+60],j,j);
                if(llListFindList(visitors,[v])>=0)
                    llDialog(v,"Manage one House Mei tag at a time.",["Add House","Add Domme","Add Subbie","Remove House","Remove Domme","Remove Subbie","Cancel"],channel);
            }else{send(v,"touch","");llRegionSayTo(v,0,"Check your IM from Sparkles. Once joined, activate House Mei and touch again.");}
        }
    }
    listen(integer ch,string name,key v,string msg)
    {
        if(ch==adminChannel){if(v==ADMIN)adminInput(msg);return;}
        if(v==ADMIN && llGetOwner()==ADMIN)return;
        integer j=llListFindList(visitors,[v]);
        if(ch!=channel||j<0)return;
        integer until=llList2Integer(expiry,j);
        visitors=llDeleteSubList(visitors,j,j);expiry=llDeleteSubList(expiry,j,j);
        if(llGetUnixTime()>until||msg=="Cancel"||agent==NULL_KEY)return;
        list words=llParseString2List(msg,[" "],[]);
        string op=llList2String(words,0);integer idx=llListFindList(names,[llList2String(words,1)]);
        if(llGetListLength(words)!=2||idx<0||(op!="Add"&&op!="Remove"))return;
        string action="tag_remove";if(op=="Add")action="tag_add";
        send(v,action,","+llList2String(roles,idx));
        llRegionSayTo(v,0,"Check your IM from Sparkles for verification.");
    }
    timer()
    {
        if(phase!=0 && llGetUnixTime()>=deadline){clear();llRegionSayTo(ADMIN,0,"Administrative request expired.");}
        integer i;
        for(i=llGetListLength(visitors)-1;i>=0;--i)if(llList2Integer(expiry,i)<llGetUnixTime()){
            visitors=llDeleteSubList(visitors,i,i);expiry=llDeleteSubList(expiry,i,i);
        }
    }
    changed(integer c){if(c&CHANGED_OWNER)llResetScript();}
    on_rez(integer p){llResetScript();}
}
