# Sample data

- `accounts.csv`: accounts, `id,owner,kind` (`personal`, `business`, `merchant`).
- `transactions.csv`: transactions, `id,timestamp,from,to,amount,type`.
  - `timestamp` is `YYYY-MM-DD HH:MM:SS` (UTC);
  - `amount` has up to two decimals, with a dot or a comma;
  - `type` is `payment`, `transfer`, `withdrawal` (no `to`) or `deposit` (no `from`).

Fields with a comma are quoted: `"Koval, Petro"`; quotes inside a field are doubled: `"Sunflower ""Agro"" Ltd"`.

Transactions T0012–T0017 are a deliberate card testing case: five purchases of 1.00 within a minute, then a large
one at the same online shop. The default rules find it. This sample is also built into the app (**Sample**).

`rules-precise.json` turns off the plain deviation rule and keeps the composite "Unusual large amount" (the
`composites` section holds composite rules as trees). Open it with
**File → Open Rule Settings…**, generate data and look at **Rule Quality**: the precision of all rules together goes
from 79 % to 98 %. Or keep your rules and use **Compare With…** on the Rules tab to see the difference.
