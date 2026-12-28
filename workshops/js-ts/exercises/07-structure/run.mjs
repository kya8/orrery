import { label } from "./label.mts";

const catalog = { name: "Vega", altitude: 58, magnitude: 0.03 };
const handwritten = { name: "Rigel", altitude: 34 };
console.log("Catalog   ", label(catalog));
console.log("Field note", label(handwritten));
