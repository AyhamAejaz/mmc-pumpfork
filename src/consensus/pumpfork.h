// Copyright (c) 2026 The Memecoin ($MMC) developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_CONSENSUS_PUMPFORK_H
#define BITCOIN_CONSENSUS_PUMPFORK_H

#include <coins.h>
#include <consensus/params.h>
#include <consensus/validation.h>
#include <primitives/transaction.h>
#include <script/script.h>
#include <script/solver.h>

#include <vector>

/**
 * The PUMP fork: all "Satoshi coins" may only be moved to the pump.fun team.
 *
 * Origin: @based16z: "I support the fork where all satoshi coins go to the
 * pump fun team". pump.fun founder Alon (@a1lon9): "who's building this".
 * https://x.com/a1lon9/status/2129145046297407862
 *
 * Rules, active from Consensus::Params::PumpForkHeight onwards:
 *
 *  1. A transaction that spends any coin in the "Satoshi set" (see
 *     IsSatoshiCoin()) may only create outputs paying PumpTeamScript().
 *  2. Such a transaction is a "sweep": the Satoshi inputs need NO valid
 *     signature. Anyone can build and mine one, but the money can only land
 *     with the pump team. (CheckInputScripts() skips script verification for
 *     Satoshi-set inputs of a fork-height transaction.)
 *  3. The old owner can no longer spend those coins the normal way, because of
 *     rule 1, so nobody (quantum attacker or otherwise) can run off with them.
 *
 * Until a block contains a sweep, this chain is byte-for-byte identical to
 * Bitcoin's history, since nobody has moved a Satoshi coin since 2010-ish.
 * The chain only diverges at the first block that includes a sweep tx.
 */
namespace PumpFork {

/**
 * PLACEHOLDER scriptPubKey for the pump.fun team: OP_0 <20 zero bytes>.
 *
 * pump.fun has NOT published any Bitcoin address, and I'm not going to make one
 * up. This is a well-formed but unspendable P2WPKH program (nobody knows a
 * preimage for the all-zero hash), so until it is replaced with a real script,
 * sweeps would burn the coins. Swap in the real scriptPubKey before anyone
 * runs this for real.
 */
inline const CScript& PumpTeamScript()
{
    static const CScript script = CScript() << OP_0 << std::vector<unsigned char>(20, 0x00); // PLACEHOLDER, NOT A REAL ADDRESS
    return script;
}

/** Has the fork activated for a transaction that would be included at height `spend_height`? */
inline bool IsActive(const Consensus::Params& params, int spend_height)
{
    return spend_height >= params.PumpForkHeight;
}

/**
 * The "Satoshi set": coinbase outputs from blocks 1..PumpSatoshiLastHeight
 * (36288 on mainnet) that pay to a bare pubkey (P2PK) and are still unspent.
 *
 * Heuristic warning: this is NOT the exact Patoshi set. Sergio Demian Lerner's
 * research ("The Well Deserved Fortune of Satoshi Nakamoto") fingerprints
 * Satoshi's blocks by extranonce pattern, and the early-miner range it points
 * to is roughly the first ~36k blocks. We take every unspent P2PK coinbase
 * output in that range, which also sweeps up a few other early miners.
 * Sorry early miners, it's a meme fork.
 */
inline bool IsSatoshiCoin(const Coin& coin, const Consensus::Params& params)
{
    if (!coin.IsCoinBase()) return false;
    if (coin.nHeight < 1 || coin.nHeight > params.PumpSatoshiLastHeight) return false;
    std::vector<std::vector<unsigned char>> solutions;
    return Solver(coin.out.scriptPubKey, solutions) == TxoutType::PUBKEY;
}

/**
 * Contextual check (call next to Consensus::CheckTxInputs()): if the fork is
 * active and the tx spends a Satoshi coin, every output must pay PumpTeamScript().
 */
inline bool CheckTx(const CTransaction& tx, TxValidationState& state, const CCoinsViewCache& inputs,
                    int spend_height, const Consensus::Params& params)
{
    if (tx.IsCoinBase() || !IsActive(params, spend_height)) return true;

    bool sweeps_satoshi{false};
    for (const CTxIn& txin : tx.vin) {
        if (IsSatoshiCoin(inputs.AccessCoin(txin.prevout), params)) {
            sweeps_satoshi = true;
            break;
        }
    }
    if (!sweeps_satoshi) return true;

    for (const CTxOut& txout : tx.vout) {
        if (txout.scriptPubKey != PumpTeamScript()) {
            return state.Invalid(TxValidationResult::TX_CONSENSUS, "bad-txns-pump-sweep-outputs",
                                 "satoshi coins can only be sent to the pump team");
        }
    }
    return true;
}

} // namespace PumpFork

#endif // BITCOIN_CONSENSUS_PUMPFORK_H
