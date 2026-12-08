# Lecture 23 — The Byzantine Generals Problem

Slides: [slides.pdf](slides.pdf)

"Byzantine" means excessively complicated, but here it means **devious**. The Byzantine Empire was known for generals backstabbing each other. In computing, we don't usually expect a component to be *malicious*, but we do expect some to be **faulty**. Either way, the problem is the same: **how do the working parts of a system agree on what to do when some parts send wrong or contradictory messages?** It's a communication problem and a coordination problem. Think of five friends trying to agree on lunch while one of them is (maybe accidentally) sabotaging it.

## 1. The Setup

- A **General** gives orders.
- *n* **Lieutenants** each command troops. The troops just do what they're told.
- Lieutenants get orders from the general and can **send messages to each other**.
- They all need to act **together**, or it's chaos.

Anyone can be **disloyal**, including the general:
- A **loyal** general sends the **same** order to every lieutenant.
- A **disloyal** general sends **different** orders to different lieutenants. Then the attack fails, and he can blame the dead lieutenants.
- A **disloyal lieutenant** lies about what it heard.

**"Loyal" really means "functioning", and "disloyal" means "faulty".** It isn't permanent: working units break, broken ones get repaired, and some faults are transient (a stray bit flip).

The key design decision is **how many faulty participants the system must tolerate**. If everyone is faulty, nothing works. But at least one bad participant (even the boss) shouldn't ruin it for everyone.

## 2. Attack or Retreat

Orders are binary here: **Attack** or **Retreat**. Real systems can have more options. If there's a **tie**, everyone takes the **default** action, which is usually **Retreat**.

**Just talking isn't enough.**
- *Disloyal general, two loyal lieutenants:* G tells L1 "Attack" and L2 "Retreat". When they compare notes they disagree, but neither can tell whether the general or the other lieutenant is lying.
- *Loyal general, one disloyal lieutenant:* G tells both "Attack". The traitor tells the other "the general said Retreat". The loyal lieutenant sees the same kind of disagreement as in the first case.

### How many participants?

With **d** disloyal participants, you need **more than 3d participants** in total.
- If the general is loyal, at least **2d** loyal lieutenants are needed to obey the orders.
- If the general is disloyal, at least **2d + 1** loyal lieutenants are needed to agree on a course of action.

So 3 participants (G + 2 L) can't tolerate even 1 traitor, but 4 can.

## 3. At Most One Traitor: One Round

Each lieutenant:
1. Gets the general's order.
2. Sends it to every other lieutenant.
3. Builds a **vector** of what everyone reported. Its own entry is what the general told it directly.
4. Takes the **majority**.

Just counting votes would also work, but the vector makes it easier to work out **who the traitor was** later.

## 4. Two Traitors: Two Rounds

One round isn't enough with 2 traitors. Example: a disloyal general sends mixed orders to 7 lieutenants, one of whom is a **collaborator**. The 6 loyal lieutenants split 3 Attack / 3 Retreat. The collaborator tells **half** of them "Attack" and the other half "Retreat". Now half the loyal lieutenants see an Attack majority and half see a Retreat majority. Disaster.

**The fix:** in a **second round**, each lieutenant also forwards **its whole vector** to everyone ("here's what everyone told me the general said"). Each lieutenant builds a **table**:
- **Row *i*** is what lieutenant *i* says it heard.
- Entry **v*ij*** means "lieutenant *i* says lieutenant *j* reported the general said *v*".

```
 General  L1    L2    L3    L4    L5    L6
   ?      v1,1  v1,2  v1,3  v1,4  v1,5  v1,6
   ?      v2,1  v2,2  ...
   ...
```

Then, from your own point of view (say you're L1):
1. **Remove the diagonal.** Each lieutenant obviously agrees with itself, so those entries tell you nothing.
2. **Replace your own column** (L1) with what the general **actually** told you. You don't care what others *think* you said.
3. Take the **majority of each column**. That's your best guess at what the general told each lieutenant.
4. Take the **majority of those**. That's the decision.

### Example: loyal general says Attack, L5 and L6 are traitors (always say Retreat)

L1's table after removing the diagonal and fixing column L1:

```
 General  L1  L2  L3  L4  L5  L6
   ?      .   A   A   A   R   R
   ?      A   .   A   A   R   R
   ?      A   A   .   A   R   R
   ?      A   A   A   .   R   R
   ?      A   R   R   R   .   R
   ?      A   R   R   R   R   .
Majority: A   A   A   A   R   R   →  4 A, 2 R  →  ATTACK
```

With one fewer loyal lieutenant, the columns could **tie**, and the army would take the default (Retreat) even though the general said Attack.

### Example: disloyal general, L4 collaborating, 8 participants

The general sends A to L1–L3 and R to L5–L7. L4 is a traitor and could lie about anything, so in L1's table its whole row is **?**. In practice you don't know who the traitors are, and every message says *something*; the **?** is a teaching device.

```
 General  L1  L2  L3  L4  L5  L6  L7
Majority: A   A   A   ?   R   R   R   →  tie  →  default: RETREAT
```

It's a grim result, but **every loyal lieutenant takes the same action**, instead of half charging in and dying while the other half watch.

## 5. Cost

- **Three** possible traitors means **another round**: everyone forwards their *table*.
- More possible traitors means more rounds and bigger messages. Communication grows like **n²** (worst case **d·n²**).
- So tolerating many traitors is expensive. How many to tolerate is a **design decision**.

**Signatures help.** Byzantium used **wax seals**. Today we use **public-key cryptographic signatures**, so a lieutenant can't forge what the general said. Messages that aren't genuine get ignored.

**Where this shows up:** spaceflight (redundant flight computers voting), cryptocurrency, and any system where independent agents each decide what to do. Pretending it won't happen isn't a solution.

---

## New Functions Introduced

None. This lecture is about an algorithm.

## Exercises

1. [ex1_one_traitor.md](ex1_one_traitor.md): one round of voting with at most one traitor, and the 3d + 1 rule.
2. [ex2_two_traitors.md](ex2_two_traitors.md): build and reduce a second-round table with two traitors.
