#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using Int = std::int64_t;
using Wide = __int128_t;
constexpr Int scale = 1LL << 48;
constexpr Int t_scale = 10000000;
constexpr Int tau = 1768559438007110;
constexpr Int log_ten_upper = 648120085424803;
constexpr Int log_center = 8425561110522434;
constexpr Int gain_coefficient = -878272839438814;
constexpr unsigned n_exp = 22;
constexpr unsigned n = 1u << n_exp;
constexpr Int period = 6;
constexpr Int step = period * (scale / n);
constexpr int kmax = 10;

struct Z {
    Int r=0, i=0;
};
struct Window {
    Int two_p, denom, half, delta;
};
constexpr Window w1{821803,199961957034766,81512896754162,848929809};
constexpr Window w2{1643606,233261884063703,48213040890169,604327423};

Wide round_quot(Wide a, Wide d) {
    return a >= 0 ? (a + d/2)/d : -((-a + d/2)/d);
}
Int fixed_mul(Int a,Int b) {
    const Wide product = static_cast<Wide>(a)*b;
    // Constant denominator lets GCC use integer shifts instead of division.
    const Wide off = scale/2;
    return static_cast<Int>(product>=0 ? (product+off)>>48 : -((-product+off)>>48));
}
Int fixed_div(Int a,Int b) {
    return static_cast<Int>(round_quot(static_cast<Wide>(a)*scale,b));
}
Z operator+(Z a,Z b){return {a.r+b.r,a.i+b.i};}
Z operator-(Z a,Z b){return {a.r-b.r,a.i-b.i};}
Z operator*(Z a,Z b) {
    return {fixed_mul(a.r,b.r)-fixed_mul(a.i,b.i),fixed_mul(a.r,b.i)+fixed_mul(a.i,b.r)};
}

Z cis(Wide phase) {
    const Wide q=round_quot(phase,tau);
    const Int a=static_cast<Int>(phase-q*tau);
    const Int a2=fixed_mul(a,a);
    Int ct=scale,st=a,cosine=ct,sine=st;
    for(int j=1;j<=15;j++){
        ct=static_cast<Int>(round_quot(-static_cast<Wide>(ct)*a2,static_cast<Wide>(scale)*(2*j-1)*(2*j)));
        st=static_cast<Int>(round_quot(-static_cast<Wide>(st)*a2,static_cast<Wide>(scale)*(2*j)*(2*j+1)));
        cosine+=ct;
        sine+=st;
    }
    return {cosine,sine};
}
Z kernel_window(const Window& w,Int g) {
    const Wide p=static_cast<Wide>(w.two_p)*t_scale;
    const Wide real=p+t_scale, imag=2*static_cast<Wide>(g);
    const Wide sigma=real*real+imag*imag;
    constexpr Wide prep_scale=Wide{1}<<37;
    constexpr Int lift=1<<11;
    const Z rat{
        static_cast<Int>(round_quot(p*real*prep_scale,sigma))*lift,
        static_cast<Int>(round_quot(-p*imag*prep_scale,sigma))*lift
    };
    const Z b=cis(round_quot(-static_cast<Wide>(g)*w.delta,t_scale));
    const Z num{scale-fixed_mul(w.half,b.r),-fixed_mul(w.half,b.i)};
    const Z response=rat*num;
    return {fixed_div(response.r,w.denom),fixed_div(response.i,w.denom)};
}
Z coefficient(Int g) {
    const Wide t2=static_cast<Wide>(t_scale)*t_scale;
    const Wide twice_g=2*static_cast<Wide>(g);
    const Wide rho_den=t2+twice_g*twice_g;
    const Z rho_inv{
        static_cast<Int>(round_quot(2*t2*scale,rho_den)),
        static_cast<Int>(round_quot(-2*twice_g*t_scale*scale,rho_den))
    };
    return rho_inv * kernel_window(w1,g) * kernel_window(w2,g);
}
Int fixed_exp(Int a) {
    Int t=scale,sum=t;
    for(int k=1;k<=23;k++){
        t=static_cast<Int>(round_quot(static_cast<Wide>(t)*a,static_cast<Wide>(scale)*k));
        sum+=t;
    }
    return sum;
}
void positive_dft(std::vector<Z>& data,const std::vector<Z>& twiddle,
                  const std::vector<std::uint32_t>& rev) {
    for(unsigned j=0;j<n;j++){
        if(j<rev[j])std::swap(data[j],data[rev[j]]);
    }
    for(unsigned half=1;half<n;half<<=1){
        const auto span=half<<1;
        const auto increment=n/span;
        for(unsigned p=0;p<n;p+=span){
            for(unsigned j=0;j<half;j++){
                const auto a=data[p+j],b=data[p+j+half]*twiddle[j*increment];
                data[p+j]=a+b;
                data[p+j+half]=a-b;
            }
        }
    }
}
Int read_nanounits(const std::string& row) {
    Int x=0;
    for(char c:row){
        if(c>='0'&&c<='9')x=x*10+(c-'0');
    }
    return x;
}
void show(const char* label,Int a) {
    std::cout << label<<" encoded "<<a<<" = "<<std::setprecision(13)
              <<static_cast<long double>(a)/scale<<"\n";
}

int main() {
    std::ifstream table("zeros6.txt");
    if(!table) {
        std::cerr<<"Could not read zeros6.txt\n";
        return 2;
    }
    std::vector<Z> terms;
    std::vector<unsigned> bins;
    std::vector<Int> off_frequency;
    Int d4_scaled_l1=0,coeff_l1=0;
    for(std::string row;std::getline(table,row);) {
        const Int nano=read_nanounits(row);
        // Round the table centers to a 10^-7 spacing. The disturbance
        // allowance for true heights must therefore include 5*10^-8.
        const Int g=(nano+50)/100;
        if (g<14*t_scale || g>1132491*t_scale) return 2;
        const auto m=static_cast<unsigned>(round_quot(static_cast<Wide>(g)*period*scale,
                                                      static_cast<Wide>(tau)*t_scale));
        if(m>=n/2)return 3;
        const Wide tg=round_quot(static_cast<Wide>(g)*scale,t_scale);
        const auto d=static_cast<Int>(tg-round_quot(static_cast<Wide>(m)*tau,period));
        if(static_cast<Wide>(std::abs(d))*1000000>static_cast<Wide>(523600)*scale)return 4;
        bins.push_back(m);
        off_frequency.push_back(d);
        const Z w=coefficient(g);
        const Int l1=std::abs(w.r)+std::abs(w.i);
        coeff_l1+=l1;
        const Int q=static_cast<Int>(round_quot(static_cast<Wide>(g)*step,t_scale));
        const Int q2=fixed_mul(q,q),q4=fixed_mul(q2,q2);
        d4_scaled_l1+=fixed_mul(l1,q4);
        terms.push_back(w*cis(round_quot(static_cast<Wide>(g)*log_center,t_scale)));
    }
    if(terms.size()!=2001052)return 5;
    if(coeff_l1>=25*scale)return 6;
    std::vector<Z> twiddle(n/2);
    std::vector<std::uint32_t> rev(n);
    for(unsigned i=0;i<n/2;i++)twiddle[i]=cis(round_quot(static_cast<Wide>(i)*tau,n));
    for(unsigned i=1;i<n;i++)rev[i]=(rev[i>>1]>>1)|((i&1)<<(n_exp-1));
    const int edge=static_cast<int>((log_ten_upper+step-1)/step)+1;
    const int count=2*edge+1;
    std::vector<Int> values(count);
    std::vector<Int> powers(count,scale);
    std::vector<Z> transform(n);
    for(int k=0;k<kmax;k++){
        std::fill(transform.begin(),transform.end(),Z{});
        for(std::size_t i=0;i<terms.size();i++){
            transform[bins[i]]=transform[bins[i]]+terms[i];
            terms[i]=terms[i]*Z{0,static_cast<Int>(round_quot(off_frequency[i],k+1))};
        }
        positive_dft(transform,twiddle,rev);
        for(int j=0;j<count;j++){
            const auto q=j-edge;
            values[j]+=2*fixed_mul(transform[static_cast<unsigned>(q)&(n-1)].r,powers[j]);
            powers[j]=fixed_mul(powers[j],q*step);
        }
        std::cerr << "DFT "<<k+1<<"/"<<kmax<<"\n";
    }
    for(int j=0;j<count;j++){
        const auto q=j-edge;
        values[j]+=fixed_mul(gain_coefficient,fixed_exp(static_cast<Int>(round_quot(q*step,2))))
            +static_cast<Int>(round_quot(13*static_cast<Wide>(scale),100));   // .900 - .770
    }
    const auto mesh=*std::max_element(values.begin(),values.end());
    Int control1=std::numeric_limits<Int>::min(),control2=control1;
    for(int j=1;j+2<count;j++){
        const Int a=values[j-1],b=values[j],c=values[j+1],d=values[j+2];
        control1=std::max(control1,static_cast<Int>(round_quot(-2*a+15*b+6*c-d,18)));
        control2=std::max(control2,static_cast<Int>(round_quot(-a+6*b+15*c-2*d,18)));
    }
    show("grid",mesh);
    show("control1",control1);
    show("control2",control2);
    show("preparation_l1",coeff_l1);
    show("interpolation_l1",static_cast<Int>(round_quot(6*static_cast<Wide>(d4_scaled_l1),128)));
    std::cout<<"points "<<count<<"\n";
    if(100*static_cast<Wide>(std::max({mesh,control1,control2})) > -24*static_cast<Wide>(scale))return 7;
    if(1000*6*static_cast<Wide>(d4_scaled_l1)>126*128*static_cast<Wide>(scale))return 8;
    return 0;
}
