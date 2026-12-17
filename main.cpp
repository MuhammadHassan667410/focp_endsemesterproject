// =====================================================================
//  main.cpp  -  WRITTEN BY MEMBER 1
//
//  The program starts here. main() creates the wallets, the mempool and
//  the chain, then shows the menu again and again until the user picks 0.
//  Each menu option calls functions from the three member files.
// =====================================================================

#include <iostream>
#include <cstdlib>      // srand
#include <ctime>        // time
#include <crtdbg.h>     // memory-leak check in Visual Studio
#include "blockchain.h"

using namespace std;

int main()
{
    // In a Visual Studio debug run (F5), this reports any memory we
    // forgot to delete in the Output window.
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

    // start the random numbers from the clock, so keys differ every run
    srand((unsigned)time(0));

    WalletList wallets = {};    // = {} sets the count to 0
    Mempool pool;
    Blockchain chain;
    Stats stats = {};           // = {} sets every number to 0

    // every chain starts with the genesis block (block 0)
    initMempool(pool);
    initChain(chain);
    addBlock(chain, createGenesisBlock(chain.difficulty));

    int choice = -1;

    while (choice != 0)
    {
        showMainMenu();
        choice = (int)readNumber("Choose option (0-13): ", 0, 13);

        switch (choice)
        {
        case 1:     // ---- Create wallet ----
        {
            string name = readText("Enter wallet owner's name: ");

            if (createWallet(wallets, name))
            {
                cout << "Wallet created. Address: "
                    << wallets.items[wallets.count - 1].address << "\n";
            }
            else
            {
                cout << "Could not create the wallet (list full or empty name).\n";
            }

            break;
        }

        case 2:     // ---- Wallet balances ----
            showWalletBalances(chain, wallets);
            break;

        case 3:     // ---- Send coins ----
        {
            if (wallets.count < 2)
            {
                cout << "Create at least 2 wallets first.\n";
                break;
            }

            showWalletBalances(chain, wallets);

            string sender = readText("Sender address: ");
            string receiver = readText("Receiver address: ");

            // negative numbers are allowed here on purpose,
            // so we can show a payment being rejected
            long long amount = readNumber("Amount: ", -1000000, 1000000);
            long long fee = readNumber("Fee: ", -100000, 100000);

            // step 1: create the payment
            Transaction transaction = createTransaction(sender, receiver, amount, fee);

            // step 2: sign it with the sender's private key
            int senderIndex = findWallet(wallets, sender);

            if (senderIndex != -1)
            {
                signTransaction(transaction, wallets.items[senderIndex]);
            }

            // step 3: check it. An empty reason means it is valid.
            string reason = validateTransaction(transaction, wallets, chain, pool);

            if (reason == "")
            {
                // step 4: it waits in the mempool until a block is mined
                addToMempool(pool, transaction);
                cout << "Transaction " << transaction.id
                    << " added to the mempool.\n";
            }
            else
            {
                transaction.status = "REJECTED";
                recordRejected(stats, transaction, reason);
                cout << "Rejected: " << reason << "\n";
            }

            break;
        }

        case 4:     // ---- Show mempool ----
            showMempool(pool);
            break;

        case 5:     // ---- Mine block ----
        {
            if (wallets.count < 1)
            {
                cout << "Create a wallet first.\n";
                break;
            }

            showWalletBalances(chain, wallets);

            string miner = readText("Miner address: ");

            if (!minePendingTransactions(chain, pool, wallets, miner, stats))
            {
                cout << "Mining failed. Check the miner address.\n";
            }

            break;
        }

        case 6:     // ---- Block list ----
            showBlockList(chain);
            break;

        case 7:     // ---- Block details ----
            showBlockDetails(chain);
            break;

        case 8:     // ---- Transaction history ----
        {
            showWalletBalances(chain, wallets);

            string address = readText("Wallet address: ");
            showTransactionHistory(chain, address);

            break;
        }

        case 9:     // ---- Verify chain ----
        {
            string report;
            verifyChain(chain, wallets, report);
            cout << report << "\n";

            break;
        }

        case 10:    // ---- Tamper demo ----
            showTamperMenu(chain, wallets);
            break;

        case 11:    // ---- Save ----
        {
            bool walletsOk = saveWallets(wallets, "wallets.txt");
            bool poolOk = saveMempool(pool, "mempool.txt");
            bool chainOk = saveChain(chain, "chain.txt");

            if (walletsOk && poolOk && chainOk)
            {
                cout << "Data saved.\n";
            }
            else
            {
                cout << "Some files could not be saved.\n";
            }

            break;
        }

        case 12:    // ---- Load ----
        {
            bool walletsOk = loadWallets(wallets, "wallets.txt");
            bool poolOk = loadMempool(pool, "mempool.txt");
            bool chainOk = loadChain(chain, "chain.txt");

            if (walletsOk && poolOk && chainOk)
            {
                cout << "Data loaded.\n";
            }
            else
            {
                cout << "Some files could not be loaded.\n";
            }

            if (chainOk)
            {
                // always verify after loading, because a file can be edited
                string report;
                verifyChain(chain, wallets, report);
                cout << report << "\n";
            }
            else
            {
                // the file could not even be read, so there is nothing
                // new to verify. We keep the chain we already had.
                cout << "chain.txt was REJECTED. "
                    << "The chain in memory was not changed.\n";
            }

            break;
        }

        case 13:    // ---- Avalanche demo ----
            showAvalancheDemo();
            break;

        case 0:     // ---- Exit ----
            cout << "Exiting...\n";
            break;
        }
    }

    showSummaryReport(stats, chain, wallets);
    freeChain(chain);       // delete every block we made with new

    return 0;
}
