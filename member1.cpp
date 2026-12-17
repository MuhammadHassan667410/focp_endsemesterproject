// =====================================================================
//  member1_security.cpp  -  WRITTEN BY MEMBER 1
//
//  This file has five sections:
//    1. HASH         - turns any text into a 16-character fingerprint
//    2. CRYPTO       - makes keys, signs payments, checks signatures
//    3. WALLET       - creates wallets and calculates balances
//    4. TRANSACTION  - creates payments and checks if they are allowed
//    5. STATS        - the summary printed when the program ends
// =====================================================================

#include <iostream>
#include <cstdlib>      // rand
#include <ctime>        // time
#include "blockchain.h"

using namespace std;


// =====================================================================
//  SECTION 1: HASH
//  A hash is a fingerprint of some text. The same text always gives the
//  same hash, and a tiny change in the text gives a very different hash.
//  Our design is based on the FNV-1a hash idea.
// =====================================================================

// Our three roll numbers. They make our hash different from other teams.
const unsigned long long ROLL1 = 587467ULL;
const unsigned long long ROLL2 = 598914ULL;
const unsigned long long ROLL3 = 587571ULL;

// The starting value of the hash, built from the roll numbers
const unsigned long long SEED =
(ROLL1 * 1000003ULL + ROLL2) * 1000003ULL + ROLL3;

// Turns text into one big number
unsigned long long myHash(const string& text)
{
    unsigned long long h = SEED;

    // mix in the characters one at a time
    for (int i = 0; i < (int)text.length(); i++)
    {
        h = h ^ (unsigned char)text[i];     // XOR: mix in this character
        h = h * 1099511628211ULL;           // multiply: scramble the bits
        h = h ^ (h >> 29);                  // shift: let high bits change low bits
    }

    // one more round of mixing at the end
    h = h ^ (h >> 32);
    h = h * 14029467366897019727ULL;
    h = h ^ (h >> 29);

    return h;
}

// Turns the big number into 16 hexadecimal characters (0-9 and a-f)
string toHex(unsigned long long value)
{
    const char digits[] = "0123456789abcdef";
    string result = "0000000000000000";

    // fill from the right side, one hex digit at a time
    for (int i = 15; i >= 0; i--)
    {
        result[i] = digits[value % 16];
        value = value / 16;
    }

    return result;
}

// The function everyone uses: text in, 16-character hash out
string hashText(const string& text)
{
    return toHex(myHash(text));
}

// Shows that changing one character changes almost the whole hash
void showAvalancheDemo()
{
    string first = "Ali pays Sara 50";
    string second = "Ali pays Sara 51";

    string firstHash = hashText(first);
    string secondHash = hashText(second);

    cout << "\n--- Avalanche Demo ---\n";
    cout << first << "  ->  " << firstHash << "\n";
    cout << second << "  ->  " << secondHash << "\n";

    // count how many of the 16 characters are different
    int different = 0;

    for (int i = 0; i < 16; i++)
    {
        if (firstHash[i] != secondHash[i])
        {
            different++;
        }
    }

    cout << different << " of 16 characters are different.\n";
}


// =====================================================================
//  SECTION 2: CRYPTO
//  A simple version of RSA. Every wallet has two keys:
//    private key (d, n) - secret, used to SIGN a payment
//    public key  (e, n) - known to all, used to CHECK the signature
//  It is a toy: the numbers are far too small to be really secure.
// =====================================================================

// A prime number can only be divided by 1 and itself
bool isPrime(unsigned long long number)
{
    if (number < 2)
    {
        return false;
    }

    // we only need to try divisors up to the square root
    for (unsigned long long divisor = 2; divisor * divisor <= number; divisor++)
    {
        if (number % divisor == 0)
        {
            return false;       // it divides exactly, so not prime
        }
    }

    return true;
}

// Greatest common divisor, using Euclid's method
unsigned long long findGcd(unsigned long long first, unsigned long long second)
{
    while (second != 0)
    {
        unsigned long long remainder = first % second;
        first = second;
        second = remainder;
    }

    return first;
}

// Calculates (base ^ exponent) % modulus without the number overflowing.
// It squares the base again and again instead of multiplying one by one.
unsigned long long powerMod(unsigned long long base, unsigned long long exponent,
    unsigned long long modulus)
{
    unsigned long long result = 1;
    base = base % modulus;

    while (exponent > 0)
    {
        if (exponent % 2 == 1)
        {
            result = (result * base) % modulus;
        }

        base = (base * base) % modulus;
        exponent = exponent / 2;
    }

    return result;
}

// Makes the public and private key of a wallet
void generateKeys(Wallet& wallet)
{
    unsigned long long e = 65537;       // the usual public exponent
    unsigned long long p, q, phi;

    // pick two different random primes until e and phi share no divisor
    do
    {
        do
        {
            p = 10000 + rand() % 20000;
        } while (!isPrime(p));

        do
        {
            q = 10000 + rand() % 20000;
        } while (!isPrime(q) || q == p);

        phi = (p - 1) * (q - 1);

    } while (findGcd(e, phi) != 1);

    // find d so that (d * e) % phi == 1
    unsigned long long k = 1;

    while ((k * phi + 1) % e != 0)
    {
        k++;
    }

    wallet.n = p * q;
    wallet.e = e;
    wallet.d = (k * phi + 1) / e;
}

// Signing: hash the payment, then lock the hash with the PRIVATE key
void signTransaction(Transaction& transaction, const Wallet& sender)
{
    unsigned long long h = myHash(getTransactionData(transaction)) % sender.n;

    transaction.signature = powerMod(h, sender.d, sender.n);
}

// Checking: unlock the signature with the PUBLIC key.
// If we get the hash of the payment back, the signature is real.
bool verifySignature(const Transaction& transaction, const Wallet& sender)
{
    // the wallet's address must really come from its public key
    if (makeAddress(sender.e, sender.n) != sender.address)
    {
        return false;
    }

    // the payment must be from this wallet
    if (transaction.sender != sender.address)
    {
        return false;
    }

    if (transaction.signature >= sender.n)
    {
        return false;
    }

    unsigned long long expected =
        myHash(getTransactionData(transaction)) % sender.n;

    return powerMod(transaction.signature, sender.e, sender.n) == expected;
}


// =====================================================================
//  SECTION 3: WALLET
// =====================================================================

// The address is "W" + the first 10 characters of the public key's hash
string makeAddress(unsigned long long exponent, unsigned long long modulus)
{
    return "W" + hashText(to_string(exponent) + ":" + to_string(modulus))
        .substr(0, 10);
}

// Returns the position of the wallet with this address, or -1 if not found
int findWallet(const WalletList& wallets, const string& address)
{
    for (int i = 0; i < wallets.count; i++)
    {
        if (wallets.items[i].address == address)
        {
            return i;
        }
    }

    return -1;
}

// Adds a new wallet at the end of the list. Returns false if it cannot.
bool createWallet(WalletList& wallets, const string& name)
{
    if (wallets.count >= MAX_WALLETS || name.empty())
    {
        return false;
    }

    Wallet& wallet = wallets.items[wallets.count];
    wallet.name = name;

    // make keys again if another wallet already has the same address
    do
    {
        generateKeys(wallet);
        wallet.address = makeAddress(wallet.e, wallet.n);

    } while (findWallet(wallets, wallet.address) != -1);

    wallets.count++;

    return true;
}

// Walks through every block and adds up the money of one address
long long getBalance(const Blockchain& chain, const string& address)
{
    long long balance = 0;

    for (Block* block = chain.head; block != nullptr; block = block->next)
    {
        for (int i = 0; i < block->txCount; i++)
        {
            const Transaction& t = block->transactions[i];

            if (t.receiver == address)
            {
                balance += t.amount;            // money coming in
            }

            if (t.sender == address)
            {
                balance -= t.amount + t.fee;    // money going out
            }
        }
    }

    return balance;
}


// =====================================================================
//  SECTION 4: TRANSACTION
// =====================================================================

// Fills in a new payment. It is not signed yet.
Transaction createTransaction(const string& sender, const string& receiver,
    long long amount, long long fee)
{
    Transaction t;

    t.sender = sender;
    t.receiver = receiver;
    t.amount = amount;
    t.fee = fee;
    t.timestamp = time(0);
    t.signature = 0;
    t.status = "PENDING";

    // the ID is "TX" + 10 characters of a hash. rand() makes it unique
    // even if two payments have the same details.
    t.id = "TX" + hashText(
        sender + "|" + receiver + "|" +
        to_string(amount) + "|" + to_string(fee) + "|" +
        to_string(t.timestamp) + "|" + to_string(rand())
    ).substr(0, 10);

    return t;
}

// The text that gets signed: all the fields joined with |
// (the signature and status are left out)
string getTransactionData(const Transaction& transaction)
{
    return transaction.id + "|" + transaction.sender + "|" +
        transaction.receiver + "|" +
        to_string(transaction.amount) + "|" +
        to_string(transaction.fee) + "|" +
        to_string(transaction.timestamp);
}

// Hash of the whole transaction. It is used to build the Merkle root,
// so editing any field of a transaction changes the Merkle root.
string hashTransaction(const Transaction& transaction)
{
    return hashText(
        getTransactionData(transaction) + "|" +
        to_string(transaction.signature) + "|" + transaction.status
    );
}

// Checks a new payment. Returns "" if it is fine, otherwise the reason.
string validateTransaction(const Transaction& transaction,
    const WalletList& wallets, const Blockchain& chain, const Mempool& pool)
{
    if (transaction.amount <= 0 || transaction.fee < 0)
    {
        return "Amount must be positive and fee cannot be negative.";
    }

    if (transaction.sender == transaction.receiver)
    {
        return "Sender and receiver cannot be the same.";
    }

    int senderIndex = findWallet(wallets, transaction.sender);

    if (senderIndex == -1)
    {
        return "Sender wallet does not exist.";
    }

    if (findWallet(wallets, transaction.receiver) == -1)
    {
        return "Receiver wallet does not exist.";
    }

    if (!verifySignature(transaction, wallets.items[senderIndex]))
    {
        return "Invalid signature.";
    }

    // Money the sender can still use = balance on the chain
    // minus what they already promised in the mempool.
    // This stops the same coins being spent twice.
    long long available = getBalance(chain, transaction.sender) -
        getPendingSpending(pool, transaction.sender);

    if (transaction.amount > available ||
        transaction.fee > available - transaction.amount)
    {
        return "Insufficient balance.";
    }

    if (pool.count >= pool.maxSize)
    {
        return "Mempool is full.";
    }

    return "";
}


// =====================================================================
//  SECTION 5: STATS
// =====================================================================

// Remembers a rejected payment and why it was rejected
void recordRejected(Stats& stats, const Transaction& transaction,
    const string& reason)
{
    if (stats.rejectedCount < MAX_REJECTED)
    {
        stats.rejected[stats.rejectedCount] = transaction.id + ": " + reason;
        stats.rejectedCount++;
    }
}

// Returns the position of the wallet with the most coins (-1 if no wallets)
int findRichestWallet(const Blockchain& chain, const WalletList& wallets)
{
    if (wallets.count == 0)
    {
        return -1;
    }

    int richest = 0;
    long long highest = getBalance(chain, wallets.items[0].address);

    for (int i = 1; i < wallets.count; i++)
    {
        long long balance = getBalance(chain, wallets.items[i].address);

        if (balance > highest)
        {
            highest = balance;
            richest = i;
        }
    }

    return richest;
}

// Printed once, when the user exits
void showSummaryReport(const Stats& stats, const Blockchain& chain,
    const WalletList& wallets)
{
    // only divide when at least one block was mined (never divide by 0)
    double average = 0;

    if (stats.blocksMined > 0)
    {
        average = stats.totalMiningTime / stats.blocksMined;
    }

    cout << "\n========== SESSION SUMMARY ==========\n";
    cout << "Blocks mined:        " << stats.blocksMined << "\n";
    cout << "Total transactions:  " << stats.totalTransactions << "\n";
    cout << "Average mining time: " << average << " seconds\n";
    cout << "Hash attempts:       " << stats.hashAttempts << "\n";

    int richest = findRichestWallet(chain, wallets);

    if (richest == -1)
    {
        cout << "Richest wallet:      none\n";
    }
    else
    {
        string address = wallets.items[richest].address;

        cout << "Richest wallet:      " << wallets.items[richest].name
            << " (" << address << "), balance "
            << getBalance(chain, address) << "\n";
    }

    cout << "Fees collected:      " << stats.feesCollected << "\n";
    cout << "Rejected transactions: " << stats.rejectedCount << "\n";

    for (int i = 0; i < stats.rejectedCount; i++)
    {
        cout << "  " << stats.rejected[i] << "\n";
    }
}
