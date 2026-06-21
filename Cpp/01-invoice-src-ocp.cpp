// 01-invoice-srp-ocp.cpp
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <stdexcept>

using namespace std;

struct LineItem {
    string sku;
    int quantity{0};
    double unitPrice{0.0};
};

// Forward declaration of Invoice so strategies can access its context
class Invoice;

// Struct to separate invoice data from computed totals
struct InvoiceTotals {
    double subtotal{0.0};
    double discountTotal{0.0};
    double tax{0.0};
    double grandTotal{0.0};
};

// --- Abstractions and Interfaces ---

// OCP: Interface for Discount Strategy (takes Invoice context for future-proofing)
class IDiscount {
public:
    virtual ~IDiscount() = default;
    virtual double calculateDiscount(const Invoice& invoice, double subtotal) const = 0;
};

// OCP: Interface for Tax Calculation
class ITaxCalculator {
public:
    virtual ~ITaxCalculator() = default;
    virtual double calculateTax(double taxableAmount) const = 0;
};

// --- Data Classes ---

// Data Class representing an Invoice (Pure data, no strategies owned)
class Invoice {
public:
    vector<LineItem> items;
    string email;

    Invoice(const vector<LineItem>& items, const string& email)
        : items(items), email(email) {}
};

// --- Pricing Component (SRP & OCP) ---

class IPricingCalculator {
public:
    virtual ~IPricingCalculator() = default;
    virtual InvoiceTotals calculateTotals(const Invoice& invoice, const vector<shared_ptr<IDiscount>>& discounts) const = 0;
};

class StandardPricingCalculator : public IPricingCalculator {
private:
    shared_ptr<ITaxCalculator> taxCalculator;

public:
    StandardPricingCalculator(shared_ptr<ITaxCalculator> taxCalculator)
        : taxCalculator(taxCalculator) {}

    InvoiceTotals calculateTotals(const Invoice& invoice, const vector<shared_ptr<IDiscount>>& discounts) const override {
        InvoiceTotals totals;

        // 1. Pricing calculation
        for (const auto& it : invoice.items) {
            totals.subtotal += it.unitPrice * it.quantity;
        }

        // 2. Apply all discount strategies (strategies can check full invoice context now)
        for (const auto& d : discounts) {
            totals.discountTotal += d->calculateDiscount(invoice, totals.subtotal);
        }

        // 3. Tax calculation using tax calculator abstraction
        double taxableAmount = totals.subtotal - totals.discountTotal;
        totals.tax = taxCalculator->calculateTax(taxableAmount);

        // 4. Grand Total
        totals.grandTotal = taxableAmount + totals.tax;

        return totals;
    }
};

// --- SRP Concrete Implementations ---

// Concrete Discount Strategies
class PercentOffDiscount : public IDiscount {
private:
    double percentage;
public:
    PercentOffDiscount(double percentage) : percentage(percentage) {}
    double calculateDiscount(const Invoice& invoice, double subtotal) const override {
        (void)invoice; // Unused for simple percent discount, but available for other subclasses
        return subtotal * (percentage / 100.0);
    }
};

class FlatOffDiscount : public IDiscount {
private:
    double amount;
public:
    FlatOffDiscount(double amount) : amount(amount) {}
    double calculateDiscount(const Invoice& invoice, double subtotal) const override {
        (void)invoice;
        return amount;
    }
};

// Concrete Tax Calculator
class FlatRateTaxCalculator : public ITaxCalculator {
private:
    double rate;
public:
    FlatRateTaxCalculator(double rate) : rate(rate) {}
    double calculateTax(double taxableAmount) const override {
        return taxableAmount * rate;
    }
};

// Render Interface and Concrete PDF Renderer
class IInvoiceRenderer {
public:
    virtual ~IInvoiceRenderer() = default;
    virtual string render(const Invoice& invoice, const InvoiceTotals& totals) const = 0;
};

class PDFInvoiceRenderer : public IInvoiceRenderer {
public:
    string render(const Invoice& invoice, const InvoiceTotals& totals) const override {
        ostringstream pdf;
        pdf << "INVOICE\n";
        for (const auto& it : invoice.items) {
            pdf << it.sku << " x" << it.quantity << " @ " << it.unitPrice << "\n";
        }
        pdf << "Subtotal: " << totals.subtotal << "\n"
            << "Discounts: " << totals.discountTotal << "\n"
            << "Tax: " << totals.tax << "\n"
            << "Total: " << totals.grandTotal << "\n";
        return pdf.str();
    }
};

// Email Service Interface and Concrete SMTP Service
class IEmailService {
public:
    virtual ~IEmailService() = default;
    virtual void sendInvoice(const Invoice& invoice, const InvoiceTotals& totals) const = 0;
};

class SmtpEmailService : public IEmailService {
public:
    void sendInvoice(const Invoice& invoice, const InvoiceTotals& totals) const override {
        (void)totals;
        if (!invoice.email.empty()) {
            cout << "[SMTP] Sending invoice to " << invoice.email << "...\n";
        }
    }
};

// Logger Interface and Concrete Console Logger
class IInvoiceLogger {
public:
    virtual ~IInvoiceLogger() = default;
    virtual void log(const Invoice& invoice, const InvoiceTotals& totals) const = 0;
};

class ConsoleInvoiceLogger : public IInvoiceLogger {
public:
    void log(const Invoice& invoice, const InvoiceTotals& totals) const override {
        cout << "[LOG] Invoice processed for " << invoice.email << " total=" << totals.grandTotal << "\n";
    }
};

// Struct to return both the rendered PDF and computed totals
struct ProcessedInvoice {
    string renderedPdf;
    InvoiceTotals totals;
};

// --- Core Service ---
class InvoiceService {
private:
    shared_ptr<IInvoiceRenderer> renderer;
    shared_ptr<IEmailService> emailService;
    shared_ptr<IInvoiceLogger> logger;
    shared_ptr<IPricingCalculator> pricingCalculator;

public:
    InvoiceService(shared_ptr<IInvoiceRenderer> renderer,
                   shared_ptr<IEmailService> emailService,
                   shared_ptr<IInvoiceLogger> logger,
                   shared_ptr<IPricingCalculator> pricingCalculator)
        : renderer(renderer),
          emailService(emailService),
          logger(logger),
          pricingCalculator(pricingCalculator) {}

    ProcessedInvoice process(const Invoice& invoice, const vector<shared_ptr<IDiscount>>& discounts) const {
        // Delegate all pricing calculations to the isolated pricing component
        InvoiceTotals totals = pricingCalculator->calculateTotals(invoice, discounts);

        // Render PDF
        string rendered = renderer->render(invoice, totals);

        // Notify
        emailService->sendInvoice(invoice, totals);

        // Log
        logger->log(invoice, totals);

        return { rendered, totals };
    }
};

// --- Test Suite (Composition, no inheritance from InvoiceService) ---
class InvoiceTest {
private:
    InvoiceService service;

public:
    InvoiceTest()
        : service(make_shared<PDFInvoiceRenderer>(),
                  make_shared<SmtpEmailService>(),
                  make_shared<ConsoleInvoiceLogger>(),
                  make_shared<StandardPricingCalculator>(make_shared<FlatRateTaxCalculator>(0.18))) {}

    // Avoids parsing rendered strings to obtain business data
    double computeTotal(Invoice invoice, const vector<shared_ptr<IDiscount>>& discounts) {
        invoice.email = "noreply@example.com";
        auto result = service.process(invoice, discounts);
        return result.totals.grandTotal; // direct access to business data
    }
};

int main() {
    auto renderer = make_shared<PDFInvoiceRenderer>();
    auto emailService = make_shared<SmtpEmailService>();
    auto logger = make_shared<ConsoleInvoiceLogger>();
    auto taxCalculator = make_shared<FlatRateTaxCalculator>(0.18);
    auto pricingCalculator = make_shared<StandardPricingCalculator>(taxCalculator);
    InvoiceService svc(renderer, emailService, logger, pricingCalculator);

    // Create items
    vector<LineItem> items = { {"ITEM-001", 3, 100.0}, {"ITEM-002", 1, 250.0} };
    vector<shared_ptr<IDiscount>> discounts = { make_shared<PercentOffDiscount>(10.0) };
    Invoice invoice(items, "customer@example.com");

    auto result = svc.process(invoice, discounts);
    cout << result.renderedPdf << endl;
    return 0;
}
