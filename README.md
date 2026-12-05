# Memecoin ($MMC): the fork where all satoshi coins go to the pump fun team

CA: soon

So this happened.

Bitcoin's quantum freeze fight is going nuts. Saylor wants old coins frozen, Ardoino says no freeze, leave Satoshi's coins as the canary. Then [@based16z](https://x.com/based16z) dropped:

> I support the fork where all satoshi coins go to the pump fun team

and pump.fun founder Alon replied:

> who's building this

[the reply](https://x.com/a1lon9/status/2129145046297407862)

This is us building it. It's Bitcoin Core v32.1 plus a small consensus patch (one branch, `satoshi-to-pump`), a new network identity, and nothing else.

## Disclaimer, read this

- This is an **experimental meme fork. It is not Bitcoin.** Coins here have no value on BTC, and nothing on this network touches real Bitcoin or anyone's real BTC.
- Its network is separate: different magic bytes, different ports, different address prefixes, different datadir (`~/.pumpfork`), no DNS seeds. It will not connect to Bitcoin nodes.
- Nobody is mining this and there is no running network yet. Until someone mines a block that sweeps a Satoshi coin, the chain history is identical to Bitcoin's.
- **The pump.fun team address is a placeholder.** pump.fun hasn't published a BTC address and I'm not going to invent one. `PumpTeamScript()` is `OP_0 <20 zero bytes>`, which nobody can spend. Swept coins would be burned until it's replaced with a real script.
- The "Satoshi set" is a heuristic (see below), not the real Patoshi set. It will also catch other early miners.
- pump.fun has not endorsed or been involved in this. Alon asked a question in a reply, that's it.
- Not audited. Not compiled or tested at the time of writing (see Status).

## What the patch does

New file: [`src/consensus/pumpfork.h`](src/consensus/pumpfork.h)

- **`PumpTeamScript()`** (line ~50): the placeholder scriptPubKey.
- **`IsSatoshiCoin()`** (line ~73): the "Satoshi set" is every unspent **P2PK coinbase output from blocks 1 to 36288**. That range is the Patoshi-era early-miner range. The exact Patoshi set comes from extranonce fingerprinting in Sergio Demian Lerner's research ("The Well Deserved Fortune of Satoshi Nakamoto"), so this is a heuristic.
- **`CheckTx()`** (line ~85): from the fork height on, a transaction that spends any Satoshi coin may only have outputs paying `PumpTeamScript()`. Otherwise it's rejected with `bad-txns-pump-sweep-outputs`.

Wiring:

- [`src/consensus/params.h`](src/consensus/params.h): new `PumpForkHeight` and `PumpSatoshiLastHeight` consensus params. Default is "never", so testnets and signet are unchanged.
- [`src/kernel/chainparams.cpp`](src/kernel/chainparams.cpp): mainnet sets `PumpForkHeight = 970000` (arbitrary, `PUMP_FORK_HEIGHT`) and `PumpSatoshiLastHeight = 36288`. Regtest uses fork height 200 and "Satoshi" blocks 1..100 so it can be tested quickly. Also here: new magic bytes (`70 75 6d f0`), port `33333`, address prefixes (`P...`, bech32 hrp `pump`), and Bitcoin's DNS and fixed seeds removed.
- [`src/validation.cpp`](src/validation.cpp): `PumpFork::CheckTx()` is called next to `CheckTxInputs()` in both the mempool path (`PreChecks`, ~line 895) and `ConnectBlock` (~line 2553). `CheckInputScripts()` (~line 2121) skips script verification for Satoshi inputs once the fork is active, so a sweep needs **no signature**. Anyone can build one, but the coins can only land with the pump team. Sweeps are never put in the script execution cache.

Net effect: after the fork height, Satoshi's coins can't be spent the normal way (the old owner can't send them anywhere but pump), and anyone can sweep them to the pump team. The chain only diverges from Bitcoin at the first block that contains a sweep.

Network identity: `-chain=main` is the default and is the pump chain in this binary (I changed mainnet in place instead of adding a new `ChainType`, to keep the patch small). Client name is "Memecoin Pump Fork", user agent `/PumpFork:.../`, datadir `~/.pumpfork`, RPC port `33332`.

Known gaps: existing unit and functional tests that assume Bitcoin mainnet constants (address vectors, magic, `CheckInputScripts` signature in `txvalidationcache_tests.cpp`) will need updating. Wallet addresses use the new prefixes.

## Build

Standard Bitcoin Core build, see [README.bitcoin.md](README.bitcoin.md) and `doc/build-unix.md`. Quick version for the node only:

```
sudo apt install build-essential cmake pkg-config libboost-dev libevent-dev libsqlite3-dev
cmake -B build -DENABLE_WALLET=OFF -DBUILD_GUI=OFF -DBUILD_TESTS=OFF -DBUILD_BENCH=OFF -DENABLE_IPC=OFF
cmake --build build -j4 --target bitcoind
```

Fast way to see the fork rule in action: run `build/bin/bitcoind -regtest`, mine 100 blocks paying to a P2PK key (`generateblock "pk(<pubkey>)" '[]'`), mine past height 200, then try to spend a block-1 coinbase to any non-team script (rejected) and to the team script (accepted, no signature checked).

## Status

Written against Bitcoin Core v32.1. **Not compiled and not tested yet.** Treat it as a readable patch, not a working network.

## License

MIT, same as Bitcoin Core. Bitcoin Core is by the Bitcoin Core developers. This is an unofficial meme fork and has nothing to do with them.
