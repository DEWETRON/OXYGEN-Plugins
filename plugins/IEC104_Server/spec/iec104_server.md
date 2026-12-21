# IEC104 Server

## Rules

- **IEC104-1** `[built]` A type 36 APDU contains no more information objects than fit within
  the IEC 104 APDU length limit. When `MaxValuesPerTelegram` requests more objects than fit in one
  APDU, all objects are sent in consecutive, valid ASDUs in their original order. This applies to
  both live events and general-interrogation snapshots; no event is dropped solely because the
  configured value exceeds the APDU capacity.

## Acceptance tests

- Unit test: with `MaxValuesPerTelegram` set to 20, both live batches and a general-interrogation
  snapshot preserve all values in order across valid ASDUs containing 16 and 4 events,
  respectively.
- Unit test: batches configured below the APDU capacity respect the configured maximum.
- Unit test: every generated ASDU fits the APDU length limit.

## Decided

## Questions
