// House Mei public kiosk v0.1.4
// Set object group to House Mei. Active group is a UI hint only;
// Sparkles independently verifies actual membership before any mutation.
string SPARKLES_NAME = "MsSparkles Resident";
key agent;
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
default
{
    state_entry()
    {
        llSetText("House Mei\nTouch to join or manage tags",<1,1,1>,1);
        channel=-1000000-(integer)llFrand(1000000000.0);
        llListen(channel,"",NULL_KEY,"");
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
        integer i;
        for(i=llGetListLength(visitors)-1;i>=0;--i)if(llList2Integer(expiry,i)<llGetUnixTime()){
            visitors=llDeleteSubList(visitors,i,i);expiry=llDeleteSubList(expiry,i,i);
        }
    }
    changed(integer c){if(c&CHANGED_OWNER)llResetScript();}
    on_rez(integer p){llResetScript();}
}
