//  member3_verify.cpp  -  WRITTEN BY MEMBER 3
//
//  This file has three sections:
//    1. UI       - the menu, safe keyboard input and the explorer screens
//    2. VERIFY   - checks every block and reports the first problem
//    3. STORAGE  - saves everything to text files and loads it back

#include <iostream>
#include <fstream>      // ifstream, ofstream (files)
#include "blockchain.h"

using namespace std;

//  SECTION 1: UI

// Prints the menu. The numbers must match the switch in main.cpp.
void showMainMenu()
{
    cout << "\n========== CampusBite Chain ==========\n";
    cout << " 1. Create wallet\n";
    cout << " 2. Wallet balances\n";
    cout << " 3. Send coins\n";
    cout << " 4. Show mempool\n";
    cout << " 5. Mine block\n";
    cout << " 6. Block list\n";
    cout << " 7. Block details\n";
    cout << " 8. Transaction history\n";
    cout << " 9. Verify chain\n";
    cout << "10. Tamper demo\n";
    cout << "11. Save\n";
    cout << "12. Load\n";
    cout << "13. Avalanche demo\n";
    cout << " 0. Exit\n";
    cout << "======================================\n";
}

// Keeps asking until the user types a number from minValue to maxValue.
// This way the program does not break if someone types letters.
long long readNumber(const string& prompt, long long minValue, long long maxValue)
{
    long long value;

    while (true)
    {
        cout << prompt;

        if (cin >> value && value >= minValue && value <= maxValue)
        {
            cin.ignore(10000, '\n');     // remove the Enter key left behind
            return value;
        }

        // if the input has ended (no keyboard), stop asking
        if (cin.eof())
        {
            return minValue;
        }

        cin.clear();                     // reset the error state of cin
        cin.ignore(10000, '\n');         // throw away the bad line

        cout << "Enter a number from " << minValue << " to " << maxValue << ".\n";
    }
}

// Reads one line of text. It asks again if the line is empty,
// because an empty name would break the save files.
string readText(const string& prompt)
{
    string line = "";

    while (line == "")
    {
        cout << prompt;

        // getline fails when the input has ended, so we stop
        if (!getline(cin, line))
        {
            return "";
        }

        // remove spaces from the start of the line
        while (line != "" && (line[0] == ' ' || line[0] == '\t'))
        {
            line.erase(0, 1);
        }

        // remove spaces from the end of the line
        while (line != "" && (line.back() == ' ' || line.back() == '\t' ||
            line.back() == '\r'))
        {
            line.pop_back();
        }
    }

    return line;
}

// One line for every block: number, how many transactions, start of the hash
void showBlockList(const Blockchain& chain)
{
    cout << "\n--- Block List (" << chain.length << " blocks) ---\n";

    // walk the linked list from the first block to the last
    for (Block* block = chain.head; block != nullptr; block = block->next)
    {
        cout << "Block " << block->index
            << " | transactions: " << block->txCount
            << " | hash: " << block->hash.substr(0, 12) << "...\n";
    }
}

// Asks for a block number and prints everything stored in that block
void showBlockDetails(const Blockchain& chain)
{
    if (chain.tail == nullptr)
    {
        cout << "The chain is empty.\n";
        return;
    }

    int number = (int)readNumber("Block number: ", 0, chain.tail->index);
    Block* block = findBlock(chain, number);

    if (block == nullptr)
    {
        cout << "Block not found.\n";
        return;
    }

    cout << "\n--- Block " << block->index << " ---\n";
    cout << "Timestamp:     " << block->timestamp << "\n";
    cout << "Previous hash: " << block->previousHash << "\n";
    cout << "Merkle root:   " << block->merkleRoot << "\n";
    cout << "Nonce:         " << block->nonce << "\n";
    cout << "Difficulty:    " << block->difficulty << "\n";
    cout << "Message:       " << block->message << "\n";
    cout << "Hash:          " << block->hash << "\n";
    cout << "Transactions:  " << block->txCount << "\n";

    for (int i = 0; i < block->txCount; i++)
    {
        // 't' is just a shorter name for this transaction
        const Transaction& t = block->transactions[i];

        cout << "  [" << i << "] " << t.id << " | "
            << t.sender << " -> " << t.receiver
            << " | amount " << t.amount
            << " | fee " << t.fee
            << " | time " << t.timestamp
            << " | signature " << t.signature
            << " | " << t.status << "\n";
    }
}

// Lists every wallet. The balance is not stored anywhere,
// it is calculated from the chain each time.
void showWalletBalances(const Blockchain& chain, const WalletList& wallets)
{
    cout << "\n--- Wallets (" << wallets.count << ") ---\n";

    if (wallets.count == 0)
    {
        cout << "No wallets yet.\n";
        return;
    }

    for (int i = 0; i < wallets.count; i++)
    {
        cout << i + 1 << ". " << wallets.items[i].name
            << " | " << wallets.items[i].address
            << " | balance " << getBalance(chain, wallets.items[i].address)
            << "\n";
    }
}

// Prints every transaction where this address sent or received coins
void showTransactionHistory(const Blockchain& chain, const string& address)
{
    cout << "\n--- History of " << address << " ---\n";

    int found = 0;

    for (Block* block = chain.head; block != nullptr; block = block->next)
    {
        for (int i = 0; i < block->txCount; i++)
        {
            const Transaction& t = block->transactions[i];

            if (t.sender == address)
            {
                cout << "Block " << block->index << " | SENT     | " << t.id
                    << " | to " << t.receiver
                    << " | amount " << t.amount
                    << " | fee " << t.fee << "\n";
                found++;
            }
            else if (t.receiver == address)
            {
                cout << "Block " << block->index << " | RECEIVED | " << t.id
                    << " | from " << t.sender
                    << " | amount " << t.amount << "\n";
                found++;
            }
        }
    }

    if (found == 0)
    {
        cout << "No transactions found for this address.\n";
    }
    else
    {
        cout << "Current balance: " << getBalance(chain, address) << "\n";
    }
}


//  SECTION 2: VERIFY
//  Each small function checks ONE thing about a block.
//  verifyChain (at the end) runs them all on every block.

// Block 0 must be exactly our team's genesis block.
// We build a fresh genesis block and compare the two hashes.
bool checkGenesis(const Block& genesis)
{
    Block* fresh = createGenesisBlock(DIFFICULTY);

    bool same = (genesis.txCount == 0 && genesis.hash == fresh->hash);

    delete fresh;       // it was made with new, so we must delete it

    return same;
}

// Calculate the hash again and compare it with the stored one.
// If anything in the block header was edited, they will be different.
bool checkBlockHash(const Block& block)
{
    return calculateBlockHash(block) == block.hash;
}

// The block must remember the hash of the block before it
bool checkPreviousLink(const Block& previous, const Block& current)
{
    return current.previousHash == previous.hash;
}

// The hash must start with the required number of zeros
bool checkProofOfWork(const Block& block, int requiredDifficulty)
{
    return block.difficulty == requiredDifficulty &&
        meetsDifficulty(block.hash, block.difficulty);
}

// Calculate the Merkle root again from the transactions.
// If any transaction was changed, the root will not match.
bool checkMerkleRoot(const Block& block)
{
    return calculateMerkleRoot(block) == block.merkleRoot;
}

// Every payment must be signed by its sender.
// Position 0 is the reward, it has no signature, so we start from 1.
bool checkSignatures(const Block& block, const WalletList& wallets)
{
    for (int i = 1; i < block.txCount; i++)
    {
        int sender = findWallet(wallets, block.transactions[i].sender);

        if (sender == -1)
        {
            return false;       // the sender's wallet does not exist
        }

        if (!verifySignature(block.transactions[i], wallets.items[sender]))
        {
            return false;
        }
    }

    return true;
}

// Returns true if this transaction ID was already used in the chain
bool isSeenId(const string seenIds[], int seenCount, const string& id)
{
    for (int i = 0; i < seenCount; i++)
    {
        if (seenIds[i] == id)
        {
            return true;
        }
    }

    return false;
}

// Replays the money of one block.
//   balances[i] is the running balance of wallet number i.
//   seenIds remembers every transaction ID, to catch a double-spend.
// Returns "" if everything is fine, otherwise the reason.
string checkBalances(const Block& block, const WalletList& wallets,
    long long balances[], string seenIds[], int& seenCount)
{
    // the genesis block has no transactions, so nothing to check
    if (block.index == 0)
    {
        return "";
    }

    // position 0 must be the reward for the miner
    if (block.txCount < 1 || block.transactions[0].sender != "COINBASE")
    {
        return "Reward transaction is missing";
    }

    long long totalFees = 0;

    // ---- the payments (position 1 onward) ----
    for (int i = 1; i < block.txCount; i++)
    {
        const Transaction& t = block.transactions[i];

        if (t.status != "CONFIRMED")
        {
            return "Transaction " + t.id + " is not CONFIRMED";
        }

        if (t.amount <= 0 || t.fee < 0)
        {
            return "Transaction " + t.id + " has a wrong amount or fee";
        }

        // the same ID twice means the same payment is repeated
        if (isSeenId(seenIds, seenCount, t.id))
        {
            return "Double-spend: transaction " + t.id + " is repeated";
        }

        int sender = findWallet(wallets, t.sender);
        int receiver = findWallet(wallets, t.receiver);

        if (sender == -1 || receiver == -1)
        {
            return "Transaction " + t.id + " uses an unknown wallet";
        }

        if (sender == receiver)
        {
            return "Transaction " + t.id + " pays its own sender";
        }

        // can the sender really pay the amount and the fee?
        if (t.amount > balances[sender] ||
            t.fee > balances[sender] - t.amount)
        {
            return "Insufficient balance for transaction " + t.id;
        }

        // move the money
        balances[sender] -= t.amount + t.fee;
        balances[receiver] += t.amount;
        totalFees += t.fee;

        // remember the ID (only if there is room in the array)
        if (seenCount < MAX_SEEN_IDS)
        {
            seenIds[seenCount] = t.id;
            seenCount++;
        }
    }

    // ---- the reward (position 0), checked last because it needs the fees ----
    const Transaction& reward = block.transactions[0];

    if (reward.status != "CONFIRMED" || reward.fee != 0)
    {
        return "Reward transaction is not valid";
    }

    if (isSeenId(seenIds, seenCount, reward.id))
    {
        return "Double-spend: reward " + reward.id + " is repeated";
    }

    int miner = findWallet(wallets, reward.receiver);

    if (miner == -1)
    {
        return "Reward goes to an unknown wallet";
    }

    // HALVING TWIST: the miner gets the reward of this block number + fees
    if (reward.amount != getBlockReward(block.index) + totalFees)
    {
        return "Wrong reward amount";
    }

    balances[miner] += reward.amount;

    if (seenCount < MAX_SEEN_IDS)
    {
        seenIds[seenCount] = reward.id;
        seenCount++;
    }

    return "";
}

// Walks the whole chain from the first block and runs every check.
// It stops at the first problem and writes the block number and reason.
bool verifyChain(const Blockchain& chain, const WalletList& wallets,
    string& report)
{
    if (chain.head == nullptr)
    {
        report = "Chain INVALID: there are no blocks";
        return false;
    }

    long long balances[MAX_WALLETS] = { 0 };    // everyone starts with 0
    string seenIds[MAX_SEEN_IDS];
    int seenCount = 0;

    Block* previous = nullptr;      // the block before the current one
    int position = 0;               // which block number we expect

    for (Block* block = chain.head; block != nullptr; block = block->next)
    {
        string reason = "";

        // The order matters: the first check that fails gives the reason.
        if (block->index != position)
        {
            reason = "Wrong index: block edited, removed or reordered";
        }
        else if (previous != nullptr && !checkPreviousLink(*previous, *block))
        {
            reason = "Previous-hash link broken";
        }
        else if (!checkMerkleRoot(*block))
        {
            reason = "Merkle root mismatch: a transaction changed";
        }
        else if (!checkBlockHash(*block))
        {
            reason = "Stored hash does not match contents";
        }
        else if (!checkProofOfWork(*block, DIFFICULTY))
        {
            reason = "Proof-of-work not satisfied";
        }
        else if (position == 0 && !checkGenesis(*block))
        {
            reason = "Genesis block altered";
        }
        else if (!checkSignatures(*block, wallets))
        {
            reason = "Invalid signature";
        }
        else
        {
            reason = checkBalances(*block, wallets, balances, seenIds,
                seenCount);
        }

        if (reason != "")
        {
            report = "Block " + to_string(position) + " INVALID: " + reason;
            return false;
        }

        previous = block;
        position++;
    }

    // the number of blocks we walked must match the stored length
    if (position != chain.length)
    {
        report = "Chain INVALID: length does not match the number of blocks";
        return false;
    }

    report = "Chain is VALID (" + to_string(position) + " blocks checked).";
    return true;
}


//  SECTION 3: STORAGE
//  FILE FORMAT: every value is written on its own line.
//  That is why no text field is allowed to be empty.
//  Files: wallets.txt, mempool.txt, chain.txt and chain.txt.tip

// Writes the 8 fields of one transaction, one per line
void writeTransaction(ostream& out, const Transaction& transaction)
{
    out << transaction.id << '\n'
        << transaction.sender << '\n'
        << transaction.receiver << '\n'
        << transaction.amount << '\n'
        << transaction.fee << '\n'
        << transaction.timestamp << '\n'
        << transaction.signature << '\n'
        << transaction.status << '\n';
}

// Reads them back in the same order. Returns false if something is wrong,
// for example letters where a number should be.
bool readTransaction(istream& in, Transaction& transaction)
{
    in >> transaction.id >> transaction.sender >> transaction.receiver
        >> transaction.amount >> transaction.fee >> transaction.timestamp
        >> transaction.signature >> transaction.status;

    return !in.fail();
}

// Note: a real system would never save the private key (d) as plain text.
// We do it only because this is a learning simulator.
bool saveWallets(const WalletList& wallets, const string& file)
{
    ofstream out(file);

    if (!out)
    {
        return false;       // the file could not be opened
    }

    out << wallets.count << '\n';

    for (int i = 0; i < wallets.count; i++)
    {
        out << wallets.items[i].name << '\n'
            << wallets.items[i].address << '\n'
            << wallets.items[i].n << '\n'
            << wallets.items[i].e << '\n'
            << wallets.items[i].d << '\n';
    }

    return !out.fail();
}

bool loadWallets(WalletList& wallets, const string& file)
{
    ifstream in(file);

    if (!in)
    {
        cout << "Could not open " << file << ".\n";
        return false;
    }

    // Read into a temporary list first. If the file is damaged,
    // the real list is not touched.
    WalletList temp = {};

    in >> temp.count;

    if (in.fail() || temp.count < 0 || temp.count > MAX_WALLETS)
    {
        cout << file << " is damaged (wrong wallet count).\n";
        return false;
    }

    for (int i = 0; i < temp.count; i++)
    {
        Wallet& w = temp.items[i];

        // a name can have spaces, so we use getline for it.
        // "in >> ws" skips the Enter left from the line before.
        getline(in >> ws, w.name);
        in >> w.address >> w.n >> w.e >> w.d;

        if (in.fail())
        {
            cout << file << " is damaged at wallet " << i + 1 << ".\n";
            return false;
        }
    }

    wallets = temp;         // everything was read, now replace the real list
    return true;
}

bool saveMempool(const Mempool& pool, const string& file)
{
    ofstream out(file);

    if (!out)
    {
        return false;
    }

    out << pool.count << '\n';

    for (int i = 0; i < pool.count; i++)
    {
        writeTransaction(out, pool.items[i]);
    }

    return !out.fail();
}

bool loadMempool(Mempool& pool, const string& file)
{
    ifstream in(file);

    if (!in)
    {
        cout << "Could not open " << file << ".\n";
        return false;
    }

    // same idea as loadWallets: fill a temporary mempool first
    Mempool temp;
    initMempool(temp);

    int count = 0;
    in >> count;

    if (in.fail() || count < 0 || count > MAX_MEMPOOL)
    {
        cout << file << " is damaged (wrong transaction count).\n";
        return false;
    }

    for (int i = 0; i < count; i++)
    {
        if (!readTransaction(in, temp.items[i]))
        {
            cout << file << " is damaged at transaction " << i + 1 << ".\n";
            return false;
        }
    }

    temp.count = count;
    pool = temp;
    return true;
}

bool saveChain(const Blockchain& chain, const string& file)
{
    if (chain.tail == nullptr)
    {
        return false;       // nothing to save
    }

    ofstream out(file);

    if (!out)
    {
        return false;
    }

    out << chain.length << '\n';

    // walk the linked list and write every block
    for (Block* block = chain.head; block != nullptr; block = block->next)
    {
        out << block->index << '\n'
            << block->timestamp << '\n'
            << block->previousHash << '\n'
            << block->merkleRoot << '\n'
            << block->nonce << '\n'
            << block->difficulty << '\n'
            << block->txCount << '\n'
            << block->message << '\n'
            << block->hash << '\n';

        for (int i = 0; i < block->txCount; i++)
        {
            writeTransaction(out, block->transactions[i]);
        }
    }

    // The "tip" file remembers how long the chain is and its last hash.
    // If someone deletes the last block from chain.txt, the rest of the
    // chain still looks fine, so we need this second file to notice it.
    ofstream tip(file + ".tip");

    if (!tip)
    {
        return false;
    }

    tip << chain.length << '\n' << chain.tail->hash << '\n';

    return !out.fail() && !tip.fail();
}

// IMPORTANT: we never recalculate a hash while loading.
// We load exactly what is in the file, and verifyChain decides if it is
// honest. Recalculating here would hide the tampering.
bool loadChain(Blockchain& chain, const string& file)
{
    ifstream in(file);

    if (!in)
    {
        cout << "Could not open " << file << ".\n";
        return false;
    }

    // build the new chain separately, so the old one stays safe on failure
    Blockchain temp;
    initChain(temp);

    int length = 0;
    in >> length;

    if (in.fail() || length < 1 || length > 100000)
    {
        cout << file << " is damaged (wrong block count).\n";
        return false;
    }

    for (int n = 0; n < length; n++)
    {
        Block* block = new Block;
        block->next = nullptr;

        string problem = "";    // stays empty while everything reads fine

        // every block starts with its number, so we read that first
        in >> block->index;

        if (in.fail() && in.eof())
        {
            problem = "the file ends here, so the block count on line 1 "
                "is wrong or blocks were deleted";
        }
        else if (in.fail())
        {
            problem = "it does not start with a block number";

            // usually this means the block before has more transactions
            // in the file than its transaction count says
            if (n > 0)
            {
                problem += ". Check the transaction count of block " +
                    to_string(n - 1);
            }
        }
        else
        {
            // the rest of the block, in the same order as in saveChain
            in >> block->timestamp >> block->previousHash
                >> block->merkleRoot >> block->nonce >> block->difficulty
                >> block->txCount;
            getline(in >> ws, block->message);      // the message has spaces
            in >> block->hash;

            if (in.fail() || block->txCount < 0 ||
                block->txCount > MAX_TX_PER_BLOCK)
            {
                problem = "a value is missing or is not a valid number";
            }
        }

        // read the transactions of this block
        for (int i = 0; problem == "" && i < block->txCount; i++)
        {
            if (!readTransaction(in, block->transactions[i]))
            {
                problem = "transaction " + to_string(i) +
                    " has a missing or wrong value";
            }
        }

        if (problem != "")
        {
            cout << "File damaged at block " << n << ": " << problem << ".\n";
            delete block;           // free what we made so nothing leaks
            freeChain(temp);
            return false;
        }

        addBlock(temp, block);
    }

    // there should be nothing left in the file after the last block
    string extra;

    if (in >> extra)
    {
        cout << "File damaged: extra data after the last block. "
            << "The block count on line 1 may be too small.\n";
        freeChain(temp);
        return false;
    }

    // compare with the tip file (only a warning, we still load)
    ifstream tip(file + ".tip");
    int tipLength = 0;
    string tipHash = "";

    tip >> tipLength >> tipHash;

    if (!tip || tipLength != temp.length || tipHash != temp.tail->hash)
    {
        cout << "WARNING: " << file << " does not match " << file
            << ".tip. Blocks may have been removed or replaced.\n";
    }

    // delete the old blocks, then use the loaded ones
    freeChain(chain);
    chain = temp;
    chain.miningReward = getBlockReward(chain.tail->index + 1);

    return true;
}
