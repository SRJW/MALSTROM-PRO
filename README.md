# Graintable Synthesizer

Sintetizador polifónico independiente de **Síntesis Graintable** inspirado funcional y arquitectónicamente en Reason Studios Malström, construido desde cero en **C++20** y **JUCE 8** para formatos **VST3**, **Audio Unit (AU)** y **Standalone**.

## Características (Arquitectura Completa)
- Motor **Graintable** real con desacoplamiento entre pitch fundamental, recorrido de tabla (`Index` + `Motion`) y resampling formántico (`Shift`), con interpolación Hermite y mipmaps anti-aliasing.
- Biblioteca original de Graintables organizadas en 8 categorías tímbricas (`Analog`, `Digital`, `Metallic`, `Organic`, `Vocal-like`, `Noise`, `Textures`, `Experimental`).
- 2 Osciladores independientes (`Osc A`, `Osc B`) con afinación (`Octave`, `Semi`, `Cent`), `Index`, `Motion`, `Shift`, `Volume` y `ADSR` pre-filtro.
- 2 Moduladores (`Mod A`, `Mod B`) con sincronización al tempo, modo One-Shot y modulación bipolar A/Both/B (Fase 3).
- 2 Filtros multimodo (`LP12`, `BP12`, `Comb+`, `Comb-`, `AM`), Envolvente de Filtro común y Waveshaper de 5 modos (Fase 3).
- Interfaz gráfica dedicada, sistema de presets XML/JSON y pruebas automatizadas DSP/Audio.

## Documentación
- [Especificación de Referencia](Documentation/REFERENCE_SPECIFICATION.md)
- [Arquitectura DSP](Documentation/DSP_ARCHITECTURE.md)
- [Guía de Compilación](Documentation/BUILD_GUIDE.md)
- [Limitaciones Conocidas y Riesgos](Documentation/KNOWN_LIMITATIONS.md)
