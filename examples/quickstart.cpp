// Reads the account and one price. Sends no orders.
#include "sign_in.hpp"

namespace sdk = metarpc::ctrader;

void quickstart(sdk::CTraderAccount& account, const sdk::CancellationToken&) {
    const auto text = [](const std::optional<sdk::Decimal>& value) { return value ? value->str() : std::string("not available"); };
    const auto summary = account.accountSummary();
    std::cout << "balance " << text(sdk::toDecimal(summary.balance())) << " " << summary.currency() << ", equity " << text(sdk::toDecimal(summary.equity())) << "\n";
    sdk::CTraderService service(account);
    const auto quote = service.quote("EURUSD");
    std::cout << "EURUSD " << text(quote.bid) << " / " << text(quote.ask) << "\n";
}

#ifndef METARPC_EXAMPLES_NO_MAIN
int main() { return examples::runSignedIn(quickstart); }
#endif
