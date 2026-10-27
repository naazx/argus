# Приклади даних

- `accounts.csv` — рахунки: `id,owner,kind` (`personal`, `business`, `merchant`).
- `transactions.csv` — операції: `id,timestamp,from,to,amount,type`.
  - `timestamp` — `YYYY-MM-DD HH:MM:SS` (UTC);
  - `amount` — у гривнях, до двох знаків після крапки;
  - `type` — `payment`, `transfer`, `withdrawal` (без `to`) або `deposit` (без `from`).

Поля з комою беруться в лапки: `"Коваль, Петро"`; лапки всередині поля подвоюються: `"ТОВ ""Сонях"""`.

Операції T0012–T0017 — навмисний сценарій card testing: п'ять покупок по 1 грн
за хвилину, а потім одна велика на тому ж сайті. Його мають знайти правила з етапу 2.
