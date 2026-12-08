# Lecture 23 — Exercise 1: One Traitor, One Round

Use one round of message exchange. Each lieutenant builds a vector:

| From the General (directly) | L1 | L2 | L3 |
|---|---|---|---|

The lieutenant's **own** entry is what the general told it. The other entries are what the other lieutenants **said** the general told them. Decide by majority, and use the default (**Retreat**) on a tie.

## Part A — Loyal general, traitorous lieutenant

General G (loyal) orders **Attack**. Lieutenants L1, L2, L3. **L3 is a traitor** and tells everyone "the general said Retreat".

1. Write L1's vector and L1's decision.
2. Write L2's vector and L2's decision.
3. Did the loyal lieutenants agree? Did they obey the general?

## Part B — Traitorous general, loyal lieutenants

G is a traitor. It tells L1 **Attack**, L2 **Attack** and L3 **Retreat**. All lieutenants are loyal and report honestly.

1. Write each lieutenant's vector and decision.
2. Did all three agree? Does it matter that they didn't do what the general "wanted"?

## Part C — Too few participants

Now there's only G, L1 and L2, and one traitor.

1. Case 1: G is loyal and says Attack; L2 lies and tells L1 "Retreat". What does L1 see?
2. Case 2: G is a traitor and tells L1 Attack and L2 Retreat; L2 honestly tells L1 "Retreat". What does L1 see?
3. Can L1 tell these two cases apart? What does that show?

## Part D — The 3d + 1 rule

1. How many participants (general included) are needed to tolerate **1** traitor? **2**? **3**?
2. Parts A and B had 4 participants. How many traitors could they tolerate?
3. Why would counting the votes alone work, but the lecture still recommends keeping the full vector?
