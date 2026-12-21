#pragma once
#include <simpleutils/Message.h>

namespace compose_sample::strings {

inline constexpr int kWindowTitle = 9000;
inline constexpr int kTitle = 9001;
inline constexpr int kBadge = 9002;
inline constexpr int kSubtitle = 9003;
inline constexpr int kFormTitle = 9004;
inline constexpr int kNamePlaceholder = 9005;
inline constexpr int kPasswordPlaceholder = 9006;
inline constexpr int kNotesPlaceholder = 9007;
inline constexpr int kGreeting = 9008;
inline constexpr int kGreetingEmpty = 9009;
inline constexpr int kCounter = 9010;
inline constexpr int kIncrement = 9011;
inline constexpr int kReset = 9012;
inline constexpr int kSubscribe = 9013;
inline constexpr int kPlanLabel = 9014;
inline constexpr int kPlanBasic = 9015;
inline constexpr int kPlanPro = 9016;
inline constexpr int kPlanEnterprise = 9017;
inline constexpr int kProgressLabel = 9018;
inline constexpr int kAlertInfo = 9019;
inline constexpr int kAlertSuccess = 9020;
inline constexpr int kButtonsTitle = 9021;
inline constexpr int kPrimary = 9022;
inline constexpr int kSecondary = 9023;
inline constexpr int kSuccess = 9024;
inline constexpr int kDanger = 9025;
inline constexpr int kWarning = 9026;
inline constexpr int kInfo = 9027;
inline constexpr int kLight = 9028;
inline constexpr int kDark = 9029;
inline constexpr int kSmall = 9030;
inline constexpr int kLarge = 9031;
inline constexpr int kBadgesTitle = 9032;
inline constexpr int kBadgePrimary = 9033;
inline constexpr int kBadgeSuccess = 9034;
inline constexpr int kBadgeWarning = 9035;
inline constexpr int kBadgeDanger = 9036;
inline constexpr int kAlertWarning = 9037;
inline constexpr int kAlertDanger = 9038;
inline constexpr int kTableTitle = 9039;
inline constexpr int kTableHint = 9040;
inline constexpr int kTableNone = 9041;
inline constexpr int kColCode = 9042;
inline constexpr int kColName = 9043;
inline constexpr int kColStock = 9044;
inline constexpr int kColStatus = 9045;
inline constexpr int kInStock = 9046;
inline constexpr int kOutStock = 9047;
inline constexpr int kLowStock = 9048;
inline constexpr int kFooter = 9049;
inline constexpr int kCheckboxState = 9050;
inline constexpr int kYes = 9051;
inline constexpr int kNo = 9052;
inline constexpr int kLastAction = 9053;
inline constexpr int kNone = 9054;

inline void registerStrings() {
  simpleutils::Message::registerStrings({
      {kWindowTitle, "simpleutils Compose · Galería Bootstrap"},
      {kTitle, "simpleutils Compose"},
      {kBadge, "Bootstrap 5"},
      {kSubtitle,
       "Galería declarativa de controles con estado, recomposición y estilo "
       "Bootstrap."},
      {kFormTitle, "Formulario de ejemplo"},
      {kNamePlaceholder, "Tu nombre"},
      {kPasswordPlaceholder, "Contraseña"},
      {kNotesPlaceholder, "Notas adicionales"},
      {kGreeting, "Hola, {0}."},
      {kGreetingEmpty,
       "Hola, invitado. Escribe tu nombre para ver la recomposición."},
      {kCounter, "Contador: {0}"},
      {kIncrement, "Incrementar"},
      {kReset, "Restablecer"},
      {kSubscribe, "Recibir novedades del boletín"},
      {kPlanLabel, "Plan seleccionado: {0}"},
      {kPlanBasic, "Básico"},
      {kPlanPro, "Profesional"},
      {kPlanEnterprise, "Empresarial"},
      {kProgressLabel, "Progreso del contador: {0}%"},
      {kAlertInfo,
       "Cada evento actualiza el estado y vuelve a componer la interfaz."},
      {kAlertSuccess,
       "Formulario listo para {0} con {1} clic(s) en el contador."},
      {kButtonsTitle, "Botones Bootstrap"},
      {kPrimary, "Primario"},
      {kSecondary, "Secundario"},
      {kSuccess, "Éxito"},
      {kDanger, "Peligro"},
      {kWarning, "Advertencia"},
      {kInfo, "Información"},
      {kLight, "Claro"},
      {kDark, "Oscuro"},
      {kSmall, "Pequeño"},
      {kLarge, "Grande"},
      {kBadgesTitle, "Insignias y alertas"},
      {kBadgePrimary, "Primario"},
      {kBadgeSuccess, "Activo"},
      {kBadgeWarning, "Pendiente"},
      {kBadgeDanger, "Vencido"},
      {kAlertWarning, "Revisa los campos obligatorios antes de guardar."},
      {kAlertDanger, "No se pudo conectar con el servidor."},
      {kTableTitle, "Tabla de inventario"},
      {kTableHint, "Fila seleccionada: {0}"},
      {kTableNone, "ninguna"},
      {kColCode, "Código"},
      {kColName, "Producto"},
      {kColStock, "Existencias"},
      {kColStatus, "Estado"},
      {kInStock, "Disponible"},
      {kOutStock, "Agotado"},
      {kLowStock, "Bajo"},
      {kFooter,
       "simpleutils GUICompose · API declarativa al estilo Jetpack Compose con "
       "backend nativo."},
      {kCheckboxState, "Suscripción: {0}"},
      {kYes, "sí"},
      {kNo, "no"},
      {kLastAction, "Última acción: {0}"},
      {kNone, "ninguna"},
  });
}

}  // namespace compose_sample::strings
