# Lecture 23 — Exercise 2: Two Traitors, Two Rounds

Seven participants: General G and lieutenants L1–L6. G is **loyal** and orders **Attack**. **L2 and L5 are traitors**: whenever they report anything, they say **Retreat**.

## Part A — Round one

1. Write **L1's** round-one vector (General, L1, L2, …, L6). Remember L1's own entry comes straight from the general.
2. What would L1 decide from round one alone? What about **L3**?

## Part B — Round two: L1's table

In round two, every lieutenant forwards its whole vector. Loyal lieutenants forward exactly what they heard. Traitors claim everyone reported Retreat.

1. Build L1's 6 × 6 table: row *i* is what Li says each lieutenant reported. (Row 1 is your answer to A1.)
2. Remove the diagonal entries.
3. Replace column L1 with what the general actually told L1.
4. Take the majority of each column, then the overall majority. What does L1 decide?

## Part C — Thinking about it

1. Do the loyal lieutenants all reach the same decision? Do they obey the general?
2. Suppose L4 were **also** a traitor (3 traitors, 7 participants). Does the 3d + 1 rule say this can still work? What would the lecture say you need to add?
3. How do digital signatures make the traitors' job harder?
