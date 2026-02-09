#include "RadiationModel.h"
#include "Visualizer.h"
#include "VoxelIntersection.h"
#include "CanopyGenerator.h"
#include "SolarPosition.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

using namespace std;
using namespace helios;

// for string delimiter
vector<string> split (string s, string delimiter) {
    size_t pos_start = 0, pos_end, delim_len = delimiter.length();
    string token;
    vector<string> res;

    while ((pos_end = s.find (delimiter, pos_start)) != string::npos) {
        token = s.substr (pos_start, pos_end - pos_start);
        pos_start = pos_end + delim_len;
        res.push_back (token);
    }

    res.push_back (s.substr (pos_start));
    return res;
}

/*
Input parameters:
    1. Folder path
    date:
        2. Day
        3. Month
    4. Output .txt file path
*/


int main(int argc, char *argv[]){

    float pressure = 101300; //atmospheric pressure (Pa)
    float temperature = 300; //air temperature (K)
    float humidity = 0.5;    //relative humidity (-)
    float turbidity = 0.05;  //atmospheric turbidity coeff (-)

    ofstream outfile;
    outfile.open(argv[7],ios::app);
    //vector<string> res = split(argv[1], "_");
    //cout<<res[1];

    Context context; //Initialize Context

    //Output total leaf area
    std::vector< uint > pc1;
    std::vector< uint > pc2;
    std::vector< uint > pc3;
    std::vector< uint > pc4;
    pc1 = context.loadPLY(argv[1],make_vec3(0,0,0),0, "ZUP");
    pc2 = context.loadPLY(argv[2],make_vec3(0,0,0),0,"ZUP");
    pc3 = context.loadPLY(argv[3],make_vec3(0,0,0),0, "ZUP");
    pc4 = context.loadPLY(argv[4],make_vec3(0,0,0),0,"ZUP");
/*
    float total_area = 0;
    for( auto UUIDs_leaves : pc1 ){ //looping over all leaf elements
        float area = context.getPrimitiveArea(UUIDs_leaves);

        total_area = total_area + area;
    }
    outfile<<total_area<<'\t';
*/

    int month = (int)strtod(argv[5],NULL);
    int day   = (int)strtod(argv[6],NULL);
/*     int month = 6;
    int day   = 12; */
    int year  = 2022;

    Date date(month,day,year);     //current date (June 1 2018)
    context.setDate(date);

    float rho = 0.3; //reflectivity value
    float tau = 0.3; //transmissivity value
    context.setPrimitiveData( pc1, "reflectivity_PAR", rho);
    context.setPrimitiveData( pc1, "transmissivity_PAR", tau);
    context.setPrimitiveData( pc3, "reflectivity_PAR", rho);
    context.setPrimitiveData( pc3, "transmissivity_PAR", tau);

    /*soybean*/
    float rho1 = 0.25; //reflectivity value
    float tau1 = 0.2; //transmissivity value
    context.setPrimitiveData( pc2, "reflectivity_PAR", rho1);
    context.setPrimitiveData( pc2, "transmissivity_PAR", tau1);
    context.setPrimitiveData( pc4, "reflectivity_PAR", rho1);
    context.setPrimitiveData( pc4, "transmissivity_PAR", tau1);

    int UTC = 8;             //hours from UTC
    float latitude = 43.16;   //latitude in degrees
    float longitude = 124.26; //longitude in degrees
    //Date date(13,7,2021);

    SolarPosition solarposition( UTC, latitude, longitude, &context ); //initialize the solar position model

    RadiationModel radiationmodel( &context ); //initialize the radiation model
    uint SunSource = radiationmodel.addCollimatedRadiationSource(); //add the source (sun), we'll set it's direction later

    radiationmodel.addRadiationBand("PAR");
    radiationmodel.setDirectRayCount("PAR",1000); //set the ray count for source
    radiationmodel.disableEmission("PAR");
/*     radiationmodel.addRadiationBand("LW");
    radiationmodel.setDirectRayCount("LW",1000); //set the ray count for source
    radiationmodel.disableEmission("LW");
 */
    radiationmodel.updateGeometry();

    // --- 4. Loop over various hours of the day (7:00 thru 21:00) --- //

    context.setDate( date ); //set the date, which will not change


    for( int hour=6; hour<19; hour++ ){

        float sunlit_area = 0;
        float PAR_get = 0;
        float sunlit_area2 = 0;
        float PAR_get2 = 0;
        context.setTime(0,hour); //set the current time for this iteration

        //Set the correct sun position for the current date, time, latitude, etc.
        vec3 sdir = solarposition.getSunDirectionVector(); //get the solar direction from plug-in
        radiationmodel.setSourcePosition( SunSource, sdir ); //set the radiation source direction in radiation model

        // --- 6. Calculate incoming solar fluxes for the current time --- //

        //Calculate the clear-sky direct and diffuse solar flux for the current date, time, latitude, etc.
        //Calculate the clear-sky direct and diffuse solar flux for the current date, time, latitude, etc.
        float Rflux = solarposition.getSolarFlux( pressure, temperature, humidity, turbidity );
        float fdiff = solarposition.getDiffuseFraction( pressure, temperature, humidity, turbidity ); //fraction of Rflux that is diffuse
        radiationmodel.setSourceFlux( SunSource, "PAR", Rflux*(1-fdiff) ); //set the direct flux: Rflux*(1-fdiff)
        radiationmodel.setDiffuseRadiationFlux( "PAR", Rflux*fdiff ); //set the diffuse flux: Rflux*fdiff
        /*     radiationmodel.setSourceFlux( SunSource, "LW", Rflux*(1-fdiff) ); //set the direct flux: Rflux*(1-fdiff)
            radiationmodel.setDiffuseRadiationFlux( "LW", Rflux*fdiff ); //set the diffuse flux: Rflux*fdiff */
        // --- 7. Run the model --- //
        radiationmodel.runBand("PAR");


        for( auto UUIDs_leaves : pc1 ){ //looping over all leaf elements

            vec3 normal = context.getPrimitiveNormal(UUIDs_leaves);

            float PARmax = std::abs( normal*sdir );  //this is the PAR flux of a leaf with the same normal that is fully sunlit

            float PAR;
            context.getPrimitiveData( UUIDs_leaves, "radiation_flux_PAR", PAR ); //get this leaf's PAR flux

            float fsun_leaf = PAR/PARmax;  //PAR flux as a fraction of the fully sunlit flux

            float area = context.getPrimitiveArea(UUIDs_leaves);
            PAR_get = PAR_get + PAR*area;

            if( fsun_leaf>0.5 ){ //if fsun is greater than 0.5, we'll call this leaf "sunlit"
                sunlit_area += area;
            }
        }


        for( auto UUIDs_leaves2 : pc2 ){ //looping over all leaf elements

            vec3 normal = context.getPrimitiveNormal(UUIDs_leaves2);

            float PARmax = std::abs( normal*sdir );  //this is the PAR flux of a leaf with the same normal that is fully sunlit

            float PAR;
            context.getPrimitiveData( UUIDs_leaves2, "radiation_flux_PAR", PAR ); //get this leaf's PAR flux

            float fsun_leaf = PAR/PARmax;  //PAR flux as a fraction of the fully sunlit flux

            float area = context.getPrimitiveArea(UUIDs_leaves2);
            PAR_get2 = PAR_get2 + PAR*area;

            if( fsun_leaf>0.5 ){ //if fsun is greater than 0.5, we'll call this leaf "sunlit"
                sunlit_area2 += area;
            }
        }
        outfile<<PAR_get<<'\t'<<sunlit_area<<'\t'<<PAR_get2<<'\t'<<sunlit_area2<<'\t';

    }
    outfile<<endl;

/*     float sunlit_area2 = 0;
    float total_area2 = 0;
    float PAR_get2 = 0;
    for( auto UUIDs_leaves : pc2 ){ //looping over all leaf elements

      vec3 normal = context.getPrimitiveNormal(UUIDs_leaves);

      float PARmax = std::abs( normal*sdir );  //this is the PAR flux of a leaf with the same normal that is fully sunlit

      float PAR;
      context.getPrimitiveData( UUIDs_leaves, "radiation_flux_PAR", PAR ); //get this leaf's PAR flux

      float fsun_leaf = PAR/PARmax;  //PAR flux as a fraction of the fully sunlit flux

      float area = context.getPrimitiveArea(UUIDs_leaves);
      PAR_get2 = PAR_get2 + PAR*area;

      if( fsun_leaf>0.5 ){ //if fsun is greater than 0.5, we'll call this leaf "sunlit"
        sunlit_area2 += area;
      }
      total_area2 += area;

    } */

    /* Visualizer vis(1000); //Initialize the visualizer

    vis.buildContextGeometry(&context); //add all geometry in the Context to the visualizer
    vis.colorContextPrimitivesByData( "radiation_flux_PAR" ); //tell the visualizer to color based on radiation flux (primitive data)

    vis.plotUpdate(); //plot the result

    vis.printWindow(); //print to JPEG image */
    //outfile<<PAR_get<<'\t'<<total_area<<'\t'<<sunlit_area<<'\t'<<PAR_get2<<'\t'<<total_area2<<'\t'<<sunlit_area2<<endl;


    outfile.close();

    Visualizer vis(1000); //Initialize the visualizer
    vis.buildContextGeometry(&context); //add all geometry in the Context to the visualizer
    vis.colorContextPrimitivesByData( "radiation_flux_PAR" ); //tell the visualizer to color based on radiation flux (primitive data)
    vis.plotInteractive();
}
