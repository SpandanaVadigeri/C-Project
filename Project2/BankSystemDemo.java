import java.math.BigDecimal;
import java.math.RoundingMode;
import java.util.*;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.locks.Lock;
import java.util.concurrent.locks.ReentrantLock;

// ----------- Custom Exception -----------
class InsufficientBalanceException extends Exception {
    public InsufficientBalanceException(String message) {
        super(message);
    }
}

// ----------- Interface for Abstraction -----------
interface AccountInterface {
    void deposit(BigDecimal amount);
    void withdraw(BigDecimal amount) throws InsufficientBalanceException;
    BigDecimal getBalance();
    String getAccountNumber();
    void calculateInterest();
}

// ----------- Abstraction + Encapsulation + Lock-Based Threading -----------
abstract class Account implements AccountInterface {
    private String accountNumber;
    // Use BigDecimal for accurate financial calculations
    private BigDecimal balance; 
    // Explicit Lock for thread-safe operations
    private final Lock lock = new ReentrantLock();

    public Account(String accNo, BigDecimal balance) {
        this.accountNumber = accNo;
        this.balance = balance;
    }

    @Override
    public void deposit(BigDecimal amount) {
        lock.lock(); // Acquire lock
        try {
            balance = balance.add(amount);
            System.out.println(Thread.currentThread().getName() + " deposited " + amount + " to " + accountNumber);
        } finally {
            lock.unlock(); // Release lock (Crucial in finally block)
        }
    }

    @Override
    public void withdraw(BigDecimal amount) throws InsufficientBalanceException {
        lock.lock(); // Acquire lock
        try {
            if (balance.compareTo(amount) >= 0) {
                balance = balance.subtract(amount);
                System.out.println(Thread.currentThread().getName() + " withdrew " + amount + " from " + accountNumber);
            } else {
                throw new InsufficientBalanceException("Insufficient balance in " + accountNumber);
            }
        } finally {
            lock.unlock(); // Release lock
        }
    }

    @Override
    public BigDecimal getBalance() { 
        // Read operations often don't need the lock unless state consistency is paramount.
        return balance; 
    }
    
    @Override
    public String getAccountNumber() { return accountNumber; }
}

// ----------- Inheritance + Polymorphism -----------
class SavingsAccount extends Account {
    private static final BigDecimal INTEREST_RATE = new BigDecimal("0.04");

    public SavingsAccount(String accNo, BigDecimal balance) {
        super(accNo, balance);
    }

    @Override
    public void calculateInterest() {
        BigDecimal interest = getBalance().multiply(INTEREST_RATE)
                                        .setScale(2, RoundingMode.HALF_UP);
        System.out.println("SavingsAccount " + getAccountNumber() + " interest: " + interest);
    }
}

class CurrentAccount extends Account {
    public CurrentAccount(String accNo, BigDecimal balance) {
        super(accNo, balance);
    }

    @Override
    public void calculateInterest() {
        System.out.println("CurrentAccount " + getAccountNumber() + " has no interest.");
    }
}

// ----------- Runnable task for concurrent transactions (Prefer composition) -----------
class TransactionTask implements Runnable {
    private final AccountInterface account; // Use interface type
    private final BigDecimal amount;
    private final boolean isDeposit;
    private final String name;

    public TransactionTask(AccountInterface account, double amount, boolean isDeposit, String name) {
        this.account = account;
        this.amount = new BigDecimal(String.valueOf(amount)); // Convert double input safely
        this.isDeposit = isDeposit;
        this.name = name;
    }

    @Override
    public void run() {
        // Renaming the thread for better logging
        Thread.currentThread().setName(name); 
        try {
            if (isDeposit) {
                account.deposit(amount);
            } else {
                account.withdraw(amount);
            }
        } catch (InsufficientBalanceException e) {
            System.out.println(name + " error: " + e.getMessage());
        }
    }
}

// ----------- Main Class Demonstration -----------
public class BankSystemDemo {
    public static void main(String[] args) {
        
        // Use BigDecimal for initial balances
        List<AccountInterface> accounts = new ArrayList<>();
        accounts.add(new SavingsAccount("SA101", new BigDecimal("5000.00")));
        accounts.add(new CurrentAccount("CA201", new BigDecimal("3000.00")));

        // Display interest calculation (Polymorphism)
        for (AccountInterface acc : accounts) {
            acc.calculateInterest();
        }

        System.out.println("\n--- Starting Transactions (ExecutorService + Explicit Locking) ---\n");

        // 1. Use ExecutorService for managing threads
        ExecutorService executor = Executors.newFixedThreadPool(4);

        // 2. Submit TransactionTasks (Runnable)
        executor.submit(new TransactionTask(accounts.get(0), 2000.00, false, "Thread-Withdraw-Savings"));
        executor.submit(new TransactionTask(accounts.get(0), 1000.00, true, "Thread-Deposit-Savings"));
        // This withdrawal will fail
        executor.submit(new TransactionTask(accounts.get(1), 4000.00, false, "Thread-Withdraw-Current")); 
        executor.submit(new TransactionTask(accounts.get(1), 1500.00, true, "Thread-Deposit-Current"));

        // 3. Shutdown the executor and wait for tasks to finish
        executor.shutdown();
        try {
            executor.awaitTermination(5, TimeUnit.SECONDS);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }

        System.out.println("\n--- Final Balances ---");
        for (AccountInterface acc : accounts) {
            System.out.println(acc.getAccountNumber() + " => Balance: " + acc.getBalance());
        }
    }
}