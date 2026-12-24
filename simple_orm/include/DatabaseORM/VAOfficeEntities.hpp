#pragma once

#include <cstdint>
#include <string>

#include "DatabaseORM/DatabaseORM.hpp"

struct CustomerEntity : public Table<CustomerEntity, std::int64_t> {
  Field<std::int64_t> id{"Id"};
  Field<std::string> name{"Name"};
  Field<std::string> lastName{"LastName"};
  Field<std::string> personalId{"PersonalId"};
  Field<std::string> email{"Email"};
  Field<std::string> phone{"Phone"};
  Field<std::string> mobile{"Mobile"};

  CustomerEntity() : Table("CUSTOMERS") {
    Register(id, name, lastName, personalId, email, phone, mobile);
    id.SetConstraints(Constraint::PrimaryKey | Constraint::AutoIncrement);
    // personalId.SetConstraints(Constraint::Unique);
  }
};

struct CustomerEntity2 : public Table<CustomerEntity2, std::int64_t> {
  Field<std::int64_t> id{"Id"};
  Field<std::string> firstname{"Name"};
  Field<std::string> lastName{"LastName"};
  Field<std::string> personalId{"PersonalId"};
  Field<std::string> email{"Email"};
  Field<std::string> phone{"Phone"};
  Field<std::string> mobile{"Mobile"};

  CustomerEntity2() : Table("CUSTOMERS") {
    Register(id, firstname, lastName, personalId, email, phone, mobile);
    id.SetConstraints(Constraint::PrimaryKey | Constraint::AutoIncrement);
    // personalId.SetConstraints(Constraint::Unique);
  }
};

struct ProductEntity : public Table<ProductEntity, std::int64_t> {
  Field<std::int64_t> id{"Id"};
  Field<std::string> description{"Description"};
  Field<double> price{"Price"};
  Field<double> stock{"Stock"};
  Field<std::string> code{"Code"};
  Field<std::string> category{"Category"};
  Field<std::string> unit{"Unit"};
  Field<double> cost{"Cost"};
  Field<double> minimumStock{"MinimumStock"};
  Field<bool> taxable{"Taxable"};
  Field<bool> active{"Active"};

  ProductEntity() : Table("PRODUCTS") {
    Register(id, description, price, stock, code, category, unit, cost,
             minimumStock, taxable, active);
    id.SetConstraints(Constraint::PrimaryKey | Constraint::AutoIncrement);
    description.SetConstraints(Constraint::NotNull);
  }
};

struct InventoryMovementEntity
    : public Table<InventoryMovementEntity, std::int64_t> {
  Field<std::int64_t> id{"Id"};
  Field<std::int64_t> productId{"ProductId"};
  Field<int> type{"Type"};
  Field<double> quantity{"Quantity"};
  Field<double> previousStock{"PreviousStock"};
  Field<double> resultingStock{"ResultingStock"};
  Field<std::string> reason{"Reason"};
  Field<std::string> dateTime{"DateTime"};

  InventoryMovementEntity() : Table("INVENTORY_MOVEMENTS") {
    Register(id, productId, type, quantity, previousStock, resultingStock,
             reason, dateTime);
    id.SetConstraints(Constraint::PrimaryKey | Constraint::AutoIncrement);
    productId.SetConstraints(Constraint::NotNull);
    reason.SetConstraints(Constraint::NotNull);
    dateTime.SetConstraints(Constraint::NotNull);
  }
};

struct InvoiceEntity : public Table<InvoiceEntity, std::int64_t> {
  Field<std::int64_t> id{"Id"};
  Field<std::string> ncf{"Ncf"};
  Field<std::string> documentType{"DocumentType"};
  Field<std::string> issueDate{"IssueDate"};
  Field<std::int64_t> customerId{"CustomerId"};
  Field<std::string> customerName{"CustomerName"};
  Field<std::string> customerTaxId{"CustomerTaxId"};
  Field<double> subtotal{"Subtotal"};
  Field<double> discountTotal{"DiscountTotal"};
  Field<double> taxableTotal{"TaxableTotal"};
  Field<double> exemptTotal{"ExemptTotal"};
  Field<double> itbisTotal{"ItbisTotal"};
  Field<double> grandTotal{"GrandTotal"};
  Field<std::string> electronicStatus{"ElectronicStatus"};
  Field<std::string> electronicXml{"ElectronicXml"};

  InvoiceEntity() : Table("INVOICES") {
    Register(id, ncf, documentType, issueDate, customerId, customerName,
             customerTaxId, subtotal, discountTotal, taxableTotal, exemptTotal,
             itbisTotal, grandTotal, electronicStatus, electronicXml);
    id.SetConstraints(Constraint::PrimaryKey | Constraint::AutoIncrement);
    ncf.SetConstraints(Constraint::NotNull | Constraint::Unique);
    documentType.SetConstraints(Constraint::NotNull);
    issueDate.SetConstraints(Constraint::NotNull);
  }
};

struct InvoiceLineEntity : public Table<InvoiceLineEntity, std::int64_t> {
  Field<std::int64_t> id{"Id"};
  Field<std::int64_t> invoiceId{"InvoiceId"};
  Field<std::int64_t> productId{"ProductId"};
  Field<std::string> description{"Description"};
  Field<double> quantity{"Quantity"};
  Field<double> unitPrice{"UnitPrice"};
  Field<double> discount{"Discount"};
  Field<double> taxableAmount{"TaxableAmount"};
  Field<double> itbisAmount{"ItbisAmount"};

  InvoiceLineEntity() : Table("INVOICE_LINES") {
    Register(id, invoiceId, productId, description, quantity, unitPrice,
             discount, taxableAmount, itbisAmount);
    id.SetConstraints(Constraint::PrimaryKey | Constraint::AutoIncrement);
    invoiceId.SetConstraints(Constraint::NotNull);
    description.SetConstraints(Constraint::NotNull);
  }
};
