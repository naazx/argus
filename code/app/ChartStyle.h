#pragma once

class QChart;
class QWidget;

// Однаковий вигляд усіх графіків: світла або темна тема Qt Charts залежно від теми системи
// і прозорий фон, щоб графік зливався з вікном.
void applyChartStyle(QChart* chart, const QWidget* host);
