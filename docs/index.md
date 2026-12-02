# CppCTrader (preview)

C++17 SDK for the MetaRPC cTrader API. It reads accounts, streams prices and trades over gRPC, so you run no trading terminal.

!!! warning "Demo accounts only for now"
    The production service currently accepts cTrader demo accounts, not live ones.

!!! note "Preview"
    The method names of this SDK may still change. Test with a demo account before you rely on it.

!!! warning "It costs money while connected"
    An open connection is billed until you call `disconnect`. The first hour is the minimum. Closing your program does not stop it.

The endpoint is `ct.mrpc.pro:443` (gRPC over TLS).

| Page | What you find there |
| :-- | :-- |
| [Getting started](getting_started.md) | build, sign in, first read |
| [CTraderAccount](account.md) | one method per API call |
| [CTraderService](service.md) | decimals, symbol names, waiting for results |
| [CTraderSugar](sugar.md) | one-line trading |
| [Trading safely](trading_safety.md) | what to do when an answer is lost |
| [Streaming](streaming.md) | live prices, positions and account figures |
| [Errors](errors.md) | `ApiException` and its codes |
