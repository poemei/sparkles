// House Mei public enrollment kiosk v0.1.3
// STNGRID1. Public touch; trusted object and owner validated by House Mei.
// Automatic tag mutations are not yet implemented.
string SPARKLES_NAME = "MsSparkles Resident";
key agent = NULL_KEY;
key lookup = NULL_KEY;
default
{
    state_entry()
    {
        llSetText("House Mei\nTouch to join", <1.0,1.0,1.0>, 1.0);
        lookup = llRequestUserKey(SPARKLES_NAME);
    }
    dataserver(key query, string data)
    {
        if (query == lookup) agent = (key)data;
    }
    touch_start(integer count)
    {
        integer i;
        for (i = 0; i < count; ++i)
        {
            key visitor = llDetectedKey(i);
            if (agent == NULL_KEY)
            {
                llRegionSayTo(visitor, 0, "Sparkles is not resolved. Please try again.");
                lookup = llRequestUserKey(SPARKLES_NAME);
            }
            else
            {
                llInstantMessage(agent, "STNGRID1|" + (string)llGenerateKey()
                    + "|@house_mei|touch|" + (string)visitor);
                llRegionSayTo(visitor, 0, "Please check your private messages from Sparkles.");
            }
        }
    }
    changed(integer change)
    {
        if (change & CHANGED_OWNER) llResetScript();
    }
    on_rez(integer parameter) { llResetScript(); }
}
