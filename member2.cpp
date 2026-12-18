//  member2_blocks.cpp  -  WRITTEN BY MEMBER 2
//
//  This file has five sections:
//    1. MEMPOOL  - the waiting room for payments that are not mined yet
//    2. TWIST    - our Halving rule: how big the mining reward is
//    3. CHAIN    - creating blocks and linking them into a list
//    4. MINING   - proof-of-work and building a new block
//    5. TAMPER   - damages a block on purpose to show it gets caught

#include <iostream>
#include <ctime>        // time, clock
#include blockchain.h

using namespace std;


//  SECTION 1: MEMPOOL

// Start with an empty waiting list
void initMempool(Mempool& pool)
{
    pool.count = 0;
    pool.maxSize = MAX_MEMPOOL;
}

// Put a payment at the end of the list (returns false if the list is full)
bool addToMempool(Mempool& pool, const Transaction& transaction)
{
    if (pool.count >= pool.maxSize)
    {
        return false;
    }

    pool.items[pool.count] = transaction;
    pool.count++;
    return true;
}

// Money this address has already promised but which is not mined yet.
// It stops someone from spending the same coins twice.
long long getPendingSpending(const Mempool& pool, const string& address)
{
    long long total = 0;

    for (int i = 0; i < pool.count; i++)
    {
        if (pool.items[i].sender == address)
        {
            total += pool.items[i].amount + pool.items[i].fee;
        }
    }

    return total;
}

void showMempool(const Mempool& pool)
{
    cout << "\n--- Mempool (" << pool.count << " pending) ---\n";

    for (int i = 0; i < pool.count; i++)
    {
        cout << i + 1 << ". " << pool.items[i].id
            << " | " << pool.items[i].sender
            << " -> " << pool.items[i].receiver
            << " | amount " << pool.items[i].amount
            << " | fee " << pool.items[i].fee << "\n";
    }
}

// Position of the payment with the biggest fee (-1 if the list is empty).
// Miners want the biggest fee first. If two fees are equal, the older wins.
int findHighestFee(const Mempool& pool)
{
    if (pool.count == 0)
    {
        return -1;
    }

    int best = 0;

    for (int i = 1; i < pool.count; i++)
    {
        if (pool.items[i].fee > pool.items[best].fee)
        {
            best = i;
        }
    }

    return best;
}

// Delete one item by moving all the later items one place to the left
void removeFromMempool(Mempool& pool, int position)
{
    if (position < 0 || position >= pool.count)
    {
        return;         // not a valid position, do nothing
    }

    for (int i = position; i < pool.count - 1; i++)
    {
        pool.items[i] = pool.items[i + 1];
    }

    pool.count--;
}


//  SECTION 2: TWIST (HALVING)
//  Blocks 1-5 pay 100, blocks 6-10 pay 50, blocks 11-12 pay 25, then 0,
//  because the total can never go above MAX_SUPPLY (800 coins).

// Reward for mining the block with this number
long long getBlockReward(int blockIndex)
{
    long long reward = START_REWARD;
    long long minted = 0;       // coins created by the earlier blocks

    // go through the blocks one by one until we reach blockIndex
    for (int i = 1; i <= blockIndex; i++)
    {
        // halve at blocks 6, 11, 16, ...
        if (i > 1 && (i - 1) % HALVING_INTERVAL == 0)
        {
            reward = reward / 2;
        }

        long long paid = reward;

        // never pay more than what is left under the supply limit
        if (paid > MAX_SUPPLY - minted)
        {
            paid = MAX_SUPPLY - minted;
        }

        if (i == blockIndex)
        {
            return paid;
        }

        minted += paid;
    }

    return 0;   // block 0 (genesis) has no reward
}

// Total new coins created by blocks 1 to lastBlockIndex
long long getTotalMinted(int lastBlockIndex)
{
    long long total = 0;

    for (int i = 1; i <= lastBlockIndex; i++)
    {
        total += getBlockReward(i);
    }

    return total;
}


//  SECTION 3: CHAIN

// The Merkle root is ONE hash that covers all transactions of a block.
// We hash the transactions, then join the hashes in pairs and hash again,
// until only one hash is left. With an odd number, the last hash is
// paired with a copy of itself.
string calculateMerkleRoot(const Block& block)
{
    if (block.txCount <= 0)
    {
        return hashText("EMPTY");
    }

    // first level: one hash for every transaction
    string level[MAX_TX_PER_BLOCK];
    int count = 0;

    for (int i = 0; i < block.txCount && i < MAX_TX_PER_BLOCK; i++)
    {
        level[count] = hashTransaction(block.transactions[i]);
        count++;
    }

    // keep pairing until one hash is left
    while (count > 1)
    {
        int newCount = 0;

        for (int i = 0; i < count; i += 2)
        {
            string left = level[i];
            string right = left;            // odd one out: pair with itself

            if (i + 1 < count)
            {
                right = level[i + 1];
            }

            level[newCount] = hashText(left + right);
            newCount++;
        }

        count = newCount;
    }

    return level[0];
}

// The hash of a block: all the header fields joined with | and hashed.
// 'hash' and 'next' are left out.
string calculateBlockHash(const Block& block)
{
    return hashText(to_string(block.index) + "|" +
        to_string(block.timestamp) + "|" +
        block.previousHash + "|" +
        block.merkleRoot + "|" +
        to_string(block.nonce) + "|" +
        to_string(block.difficulty) + "|" +
        to_string(block.txCount) + "|" +
        block.message);
}

// An empty chain has no blocks yet
void initChain(Blockchain& chain)
{
    chain.head = nullptr;
    chain.tail = nullptr;
    chain.length = 0;
    chain.difficulty = DIFFICULTY;
    chain.miningReward = START_REWARD;
}

// Makes a new empty block in memory using 'new'.
// Whoever calls this must delete it later (freeChain does that).
Block* createBlock(int index, const string& previousHash, int difficulty)
{
    Block* block = new Block;

    block->index = index;
    block->timestamp = time(0);
    block->previousHash = previousHash;
    block->merkleRoot = "";
    block->nonce = 0;
    block->difficulty = difficulty;
    block->txCount = 0;
    block->message = "-";
    block->hash = "";
    block->next = nullptr;

    return block;
}

// Block 0. It has a fixed time and message, so it is the same on every run.
Block* createGenesisBlock(int difficulty)
{
    Block* genesis = createBlock(0, "0000000000000000", difficulty);

    genesis->timestamp = GENESIS_TIME;
    genesis->message = "Team CampusBite | Azka Qasim, Fatima Nasir, "
        "Muhammad Hassan | Learning block by block";
    genesis->merkleRoot = calculateMerkleRoot(*genesis);
    mineBlock(*genesis);

    return genesis;
}

// Links a block to the end of the list
void addBlock(Blockchain& chain, Block* block)
{
    if (block == nullptr)
    {
        return;
    }

    block->next = nullptr;

    if (chain.head == nullptr)
    {
        chain.head = block;             // first block of the chain
    }
    else
    {
        chain.tail->next = block;       // old last block points to the new one
    }

    chain.tail = block;
    chain.length++;
}

// Walks the list and returns the block with this number (nullptr if none)
Block* findBlock(const Blockchain& chain, int index)
{
    for (Block* block = chain.head; block != nullptr; block = block->next)
    {
        if (block->index == index)
        {
            return block;
        }
    }

    return nullptr;
}

// Deletes every block so that no memory is leaked
void freeChain(Blockchain& chain)
{
    Block* current = chain.head;

    while (current != nullptr)
    {
        Block* nextBlock = current->next;   // remember it before deleting
        delete current;
        current = nextBlock;
    }

    chain.head = nullptr;
    chain.tail = nullptr;
    chain.length = 0;
}


//  SECTION 4: MINING

// Proof-of-work rule: the hash must begin with 'difficulty' zeros
bool meetsDifficulty(const string& hash, int difficulty)
{
    if (difficulty < 0 || difficulty >(int)hash.length())
    {
        return false;
    }

    for (int i = 0; i < difficulty; i++)
    {
        if (hash[i] != '0')
        {
            return false;
        }
    }

    return true;
}

// Mining: try nonce 0, 1, 2, ... until the hash follows the rule.
// Returns how many tries it took.
unsigned long long mineBlock(Block& block)
{
    unsigned long long attempts = 1;

    block.nonce = 0;
    block.hash = calculateBlockHash(block);

    while (!meetsDifficulty(block.hash, block.difficulty))
    {
        block.nonce++;
        block.hash = calculateBlockHash(block);
        attempts++;
    }

    return attempts;
}

// Builds a new block from the waiting payments, mines it and adds it
bool minePendingTransactions(Blockchain& chain, Mempool& pool,
    const WalletList& wallets, const string& minerAddress, Stats& stats)
{
    // the miner must be a real wallet
    if (chain.tail == nullptr || findWallet(wallets, minerAddress) == -1)
    {
        return false;
    }

    Block* block = createBlock(chain.tail->index + 1, chain.tail->hash,
        chain.difficulty);

    long long totalFees = 0;
    block->txCount = 1;     // position 0 is kept for the reward

    // Fill the other positions, highest fee first
    while (block->txCount < MAX_TX_PER_BLOCK && pool.count > 0)
    {
        int best = findHighestFee(pool);
        Transaction t = pool.items[best];
        removeFromMempool(pool, best);

        // Check the payment again, because a loaded mempool file
        // could have been edited by hand.

        // money this sender already spends earlier in this same block
        long long spentHere = 0;

        for (int i = 1; i < block->txCount; i++)
        {
            if (block->transactions[i].sender == t.sender)
            {
                spentHere += block->transactions[i].amount +
                    block->transactions[i].fee;
            }
        }

        int sender = findWallet(wallets, t.sender);
        long long available = getBalance(chain, t.sender) - spentHere;

        // the basic rules
        bool valid = (sender != -1 &&
            findWallet(wallets, t.receiver) != -1 &&
            t.sender != t.receiver &&
            t.amount > 0 && t.fee >= 0);

        // the signature
        if (valid)
        {
            valid = verifySignature(t, wallets.items[sender]);
        }

        // the balance
        if (valid)
        {
            valid = (t.amount <= available && t.fee <= available - t.amount);
        }

        if (!valid)
        {
            recordRejected(stats, t, "Failed the check before mining.");
            continue;       // skip this payment and take the next one
        }

        t.status = "CONFIRMED";
        block->transactions[block->txCount] = t;
        block->txCount++;
        totalFees += t.fee;
    }

    // Coinbase: the miner gets the block reward plus all the fees
    long long reward = getBlockReward(block->index);

    Transaction coinbase = createTransaction("COINBASE", minerAddress,
        reward + totalFees, 0);
    coinbase.status = "CONFIRMED";
    block->transactions[0] = coinbase;

    block->merkleRoot = calculateMerkleRoot(*block);

    cout << "Mining block " << block->index << "...\n";

    // measure how long the mining takes
    clock_t start = clock();
    unsigned long long attempts = mineBlock(*block);
    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;

    addBlock(chain, block);
    chain.miningReward = getBlockReward(block->index + 1);

    // update the numbers for the summary report
    stats.blocksMined++;
    stats.totalTransactions += block->txCount - 1;   // payments only
    stats.totalMiningTime += seconds;
    stats.hashAttempts += attempts;
    stats.feesCollected += totalFees;

    cout << "Block mined! Hash: " << block->hash << "\n";
    cout << "Nonce: " << block->nonce << " | Attempts: " << attempts
        << " | Time: " << seconds << " s\n";
    cout << "Reward: " << reward << " + fees: " << totalFees << "\n";

    return true;
}


//  SECTION 5: TAMPER DEMO
//  We damage a block on purpose, then run the verifier to show that
//  every kind of cheating is caught.

void showTamperMenu(Blockchain& chain, const WalletList& wallets)
{
    if (chain.length < 2)
    {
        cout << "Mine at least one block first.\n";
        return;
    }

    cout << "\n--- Tamper Menu ---\n";
    cout << "1. Change an amount          (caught by Merkle root)\n";
    cout << "2. Change a nonce            (caught by block hash)\n";
    cout << "3. Change previous hash      (caught by chain link)\n";
    cout << "4. Change amount and re-mine (caught by signature/reward)\n";
    cout << "0. Cancel\n";

    int choice = (int)readNumber("Choose attack: ", 0, 4);

    if (choice == 0)
    {
        return;
    }

    int index = (int)readNumber("Block number: ", 1, chain.tail->index);
    Block* block = findBlock(chain, index);

    if (block == nullptr)
    {
        cout << "Block not found.\n";
        return;
    }

    // attacks 1 and 4 both change the amount of one transaction
    if (choice == 1 || choice == 4)
    {
        if (block->txCount == 0)
        {
            cout << "This block has no transactions.\n";
            return;
        }

        // 0 is the reward, 1 onwards are payments
        int t = (int)readNumber("Transaction number: ", 0,
            block->txCount - 1);
        block->transactions[t].amount += 10;
    }

    if (choice == 2)
    {
        block->nonce++;
    }
    else if (choice == 3)
    {
        block->previousHash = "ffffffffffffffff";
        mineBlock(*block);      // re-mine to hide it from the hash check
    }
    else if (choice == 4)
    {
        // a clever attacker also fixes the Merkle root and mines again
        block->merkleRoot = calculateMerkleRoot(*block);
        mineBlock(*block);
    }

    cout << "Block " << index << " has been tampered with.\n";

    // now let the verifier catch it
    string report;
    verifyChain(chain, wallets, report);
    cout << report << "\n";
}