#pragma once

// A converted trigger script keeps a list of who is inside, because GECK's OnTrigger runs as long as someone is. Now and
// then Fallout 4 reports an actor gone a few milliseconds after it touched the edge, and nothing more while it walks on in.
// The script's OnTriggerLeave then strikes it off for good: Doc Mitchell sat in his chair, the chair's trigger did not know,
// and the player stayed locked on the couch. OnTriggerLeave asks Actor.GetSitState first and asks again until the answer is
// 0, so there it is 1 for as long as the actor still touches the trigger.
namespace fusionpapyrus::triggerleave {
void Load();
}
