#include "Database/DatabaseFramework.hpp"
#include "DatabaseORM/VAOfficeEntities.hpp"

#include <curl/curl.h>
#include <cstdint>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace ExampleStrings {
const std::map<std::string, std::string> Text = {
    {"validation.description", "La descripción es obligatoria."},
    {"validation.price", "El precio no puede ser negativo."},
    {"validation.quantity", "La cantidad no puede ser negativa."}};
}  // namespace ExampleStrings

struct Articulo : public Table<Articulo, int> {
  Field<int> id{"Id"};
  Field<std::string> descripcion{"Descripcion"};
  Field<double> precio{"Precio"};
  Field<int> cantidad{"Cantidad"};

  Articulo() : Table("ARTICULOS") {
    Register(id, descripcion, precio, cantidad);
    id.SetConstraints(Constraint::PrimaryKey | Constraint::AutoIncrement);
    descripcion.SetConstraints(Constraint::NotNull);
    descripcion.SetValidator(
        [](const std::string& value) { return !value.empty(); },
        ExampleStrings::Text.at("validation.description"));
    precio.SetConstraints(Constraint::NotNull);
    precio.SetValidator([](double value) { return value >= 0.0; },
                        ExampleStrings::Text.at("validation.price"));
    cantidad.SetConstraints(Constraint::NotNull);
    cantidad.SetValidator([](int value) { return value >= 0; },
                          ExampleStrings::Text.at("validation.quantity"));
  }
};

int main() {
  std::string error;
  std::string error2;
  DatabaseFramework& database = DatabaseFramework::Instance();
  // if (!database.Initialize("VAOffice.sqlite3", error) ||
  //     !Articulo::CreateTable(error) ||
  //     !CustomerEntity2::CreateTable(error2))
  // {
  //     std::cerr << error << '\n';
  //     return 1;
  // }

  if (!database.Initialize("VAOffice.sqlite3", error)) {
    std::cerr << error << '\n';
    return 1;
  }

  InvoiceLineEntity::CreateTable(error);
  CustomerEntity2::CreateTable(error2);

  Articulo articulo;
  articulo.descripcion = "Teclado mecánico";
  articulo.precio = 2500.0;
  articulo.cantidad = 10;
  if (!articulo.Insert(error)) {
    std::cerr << error << '\n';
    return 2;
  }

  std::unique_ptr<Articulo> encontrado =
      Articulo::FindById(articulo.id.Value(), error);
  if (!encontrado) {
    std::cerr << error << '\n';
    return 3;
  }

  encontrado->precio = 2300.0;
  encontrado->cantidad = 8;
  if (!encontrado->Update(error)) {
    std::cerr << error << '\n';
    return 4;
  }

  const std::vector<std::unique_ptr<Articulo>> disponibles = Articulo::Where(
      "Cantidad > ? AND Precio >= ?", {std::int64_t{0}, 1000.0}, error);
  std::cout << "Artículos disponibles: " << disponibles.size() << '\n';

  // Consulta opaca: no requiere conocer la clase Articulo.
  OpaqueTable tabla("ARTICULOS");
  const OpaqueRows filas =
      tabla.Select({"Id", "Descripcion", "Precio"}, "Cantidad > ?",
                   {std::int64_t{0}}, error, {"Descripcion"});
  for (const OpaqueRow& fila : filas) {
    std::cout << fila.Get<std::int64_t>("Id") << " | " << fila["Descripcion"]
              << " | " << fila.Get<double>("Precio") << '\n';
  }

  CustomerEntity2 customer;
  customer.firstname = "Saintz";
  customer.lastName = "Bernard";
  customer.email = "saintz.bernard@email.com";
  customer.mobile = "8889997777";
  customer.phone = "9998007777";

  if (!customer.Insert(error)) {
    std::cerr << error << '\n';
    return 2;
  }

  std::unique_ptr<CustomerEntity2> customerFound =
      CustomerEntity2::FindById(customer.id.Value(), error);
  if (!customerFound) {
    std::cerr << error << '\n';
    return 3;
  }

  if (!customerFound->Update(error)) {
    std::cerr << error << '\n';
    return 4;
  }

  const std::vector<std::unique_ptr<CustomerEntity2>> available =
      CustomerEntity2::Where("Cantidad > ? AND Precio >= ?",
                             {std::int64_t{0}, 1000.0}, error);
  std::cout << "Artículos disponibles: " << available.size() << '\n';

  // Consulta opaca: no requiere conocer la clase Articulo.
  OpaqueTable customerTable("CUSTOMERS");
  const OpaqueRows rows =
      tabla.Select({"Id", "Name", "LastName"}, "",
                   {std::int64_t{0}, std::string{""}, std::string{""}}, error);
  for (const OpaqueRow& fila : filas) {
    std::cout << fila.Get<std::int64_t>("Id") << " | " << fila["Name"] << " | "
              << fila["LastName"] << '\n';
  }

  return 0;
}
