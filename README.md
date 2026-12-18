# CampusBite Chain

A small blockchain simulator in C++ (console program) for our Fundamentals of
Computer Programming project. It records food-token payments between wallets.
Our twist is **Halving**: the mining reward halves every 5 blocks and stops
when 800 tokens exist.

## Files

| File | Written by | What is inside |
|---|---|---|
| `blockchain.h` | Everyone | Project rules, structures and the list of every function |
| `main.cpp` | Member 1 | The menu loop that connects everything |
| `member1_security.cpp` | Member 1 | Hash, keys and signatures, wallets, transactions, statistics |
| `member2_blocks.cpp` | Member 2 | Mempool, halving, blocks and chain, mining, tamper demo |
| `member3_verify.cpp` | Member 3 | Menu and explorer screens, verification, save and load |

## How to compile and run

**Visual Studio:** open the solution, add the header and the four `.cpp`
files to the project (right-click the project > Add > Existing Item), then
press `Ctrl+Shift+B` to build and `Ctrl+F5` to run.

**Developer PowerShell for VS** (inside this folder):

```
cl /EHsc /std:c++17 /W3 /Fe:chain.exe *.cpp
.\chain.exe
```

**g++** (only if installed): `g++ -std=c++17 -Wall *.cpp -o chain.exe`

## Menu guide

| Option | What it does |
|---|---|
| 1 Create wallet | Makes a wallet with keys and an address. Balance starts at 0. |
| 2 Wallet balances | Lists every wallet with its balance (calculated from the chain). |
| 3 Send coins | Creates, signs and checks a payment, then puts it in the mempool. |
| 4 Show mempool | Shows the payments waiting to be mined. |
| 5 Mine block | Mines the waiting payments (highest fee first, 4 per block). The miner gets the reward and the fees. |
| 6 Block list | One line per block. |
| 7 Block details | Every field and transaction of one block. |
| 8 Transaction history | Everything one wallet sent or received. |
| 9 Verify chain | Checks every block and reports the first problem. |
| 10 Tamper demo | Damages a block on purpose so the verifier catches it. |
| 11 Save | Writes `wallets.txt`, `mempool.txt`, `chain.txt` and `chain.txt.tip`. |
| 12 Load | Reads those files back and verifies the chain. |
| 13 Avalanche demo | Shows that one changed character changes the whole hash. |
| 0 Exit | Prints the session summary and exits. |

Addresses are long, so copy and paste them from the wallet list.

## Sample session

1. `1` create wallet "Ali", `1` create wallet "Sara".
2. `5` mine a block with Ali's address. Ali now has 100.
3. `3` send 60 from Ali to Sara with fee 2.
4. `5` mine again. Ali has 140, Sara has 60.
5. `9` verify: `Chain is VALID (3 blocks checked).`
6. `11` save.
7. `10` tamper, attack 1, block 2, transaction 1:
   `Block 2 INVALID: Merkle root mismatch: a transaction changed`
8. `12` load to get the clean chain back.

## Notes

- The tamper demo does not undo its damage. Save (11) before it and load (12)
  after it.
- The hash and the signatures are simplified for learning. They are not secure.
  The private key is saved as plain text, which a real system would never do.
